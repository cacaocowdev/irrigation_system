#include <zephyr/drivers/eeprom.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#define DT_DRV_COMPAT st_m24xxx

LOG_MODULE_REGISTER(eeprom_st_m24xxx, CONFIG_EEPROM_LOG_LEVEL);

struct eeprom_st_m24xxx_config {
  struct i2c_dt_spec i2c;
  struct gpio_dt_spec wp_gpio;
  bool readonly;
  size_t size;
};

struct eeprom_st_m24xxx_data {
	struct k_sem lock;
  struct k_mutex mtx;
	struct k_timer timer;
};

static void eeprom_st_m24xxx_write_cycle_expire(struct k_timer *timer)
{
  const struct device *dev = (const struct device *) k_timer_user_data_get(timer);
  struct eeprom_st_m24xxx_data *data = dev->data;
  k_sem_give(&data->lock);
}
static int eeprom_st_m24xxx_write_protect_set(const struct device *dev, int value)
{
	const struct eeprom_st_m24xxx_config *config = dev->config;

	if (!config->wp_gpio.port) {
		return 0;
	}

	return gpio_pin_set_dt(&config->wp_gpio, value);
}

static int eeprom_st_m24xxx_translate_addr(const struct device *dev, off_t addr)
{
  const struct eeprom_st_m24xxx_config *config = dev->config;

  return config->i2c.addr | ((addr & 0x30000) >> 16);
}

static int eeprom_st_m24xxx_read(const struct device *dev, off_t offset, void *buf,
			    size_t len)
{
  const struct eeprom_st_m24xxx_config *config = dev->config;
  struct eeprom_st_m24xxx_data *data = dev->data;

  if (offset + len > config->size) {
		LOG_ERR("attempt to read past device boundary");
		return -EINVAL;
  }
  
  k_mutex_lock(&data->mtx, K_FOREVER);
  k_sem_take(&data->lock, K_FOREVER);

  // Depending on the ic BIT 1 and 2 of the I2C address are the most significant bits of the memory address
  uint8_t i2c_addr = eeprom_st_m24xxx_translate_addr(dev, offset);

  struct i2c_msg msg[2];
  uint8_t mem_addr[2];
  sys_put_be16((uint16_t) (0xffff & offset), &mem_addr[0]);

  
  // Load address
  msg[0].buf = mem_addr;
  msg[0].len = 2;
  msg[0].flags = I2C_MSG_WRITE;

  // Read data
  msg[1].buf = buf;
  msg[1].len = len;
  msg[1].flags = I2C_MSG_READ | I2C_MSG_RESTART;
  
  int err = i2c_transfer(config->i2c.bus, msg, 2, i2c_addr);
  if (err)
  {
    LOG_ERR("Faild to read EEPROM (err %d)", err);
  }

  k_sem_give(&data->lock);
  k_mutex_unlock(&data->mtx);

  return err;
}

static int eeprom_st_m24xxx_write(const struct device *dev, off_t offset,
			     const void *buf,
			     size_t len)
{
  const struct eeprom_st_m24xxx_config *config = dev->config;
  struct eeprom_st_m24xxx_data *data = dev->data;
  int err = 0;
  if (config->readonly) {
    LOG_ERR("attempt to write to read-only device");
    return -EACCES;
  }

	if (offset + len > config->size) {
		LOG_ERR("attempt to write past device boundary");
		return -EINVAL;
  }

  k_mutex_lock(&data->mtx, K_FOREVER);
  err = eeprom_st_m24xxx_write_protect_set(dev, 0);
	if (err) {
		LOG_ERR("failed to write-enable EEPROM (err %d)", err);
    k_mutex_unlock(&data->mtx);
		return err;
	}

  // Can write only 256 bytes in one write operation
  size_t count = MIN(len, 256);
  uint8_t block[258];
  size_t to_send = len;
  off_t buf_offset = 0;

  while (to_send > 0)
  {
    k_sem_take(&data->lock, K_FOREVER);
    // Depending on the ic BIT 1 and 2 of the I2C address are the most significant bits of the memory address
    uint8_t i2c_addr = eeprom_st_m24xxx_translate_addr(dev, offset + buf_offset);

    sys_put_be16((uint16_t) (0xffff & (offset + buf_offset)), &block[0]);
    memcpy(&block[2], &((uint8_t *)buf)[buf_offset], count);

    err = i2c_write(config->i2c.bus, block, count+2, i2c_addr);
    k_timer_start(&data->timer, K_MSEC(20), K_NO_WAIT);
    if (err)
    {
      LOG_ERR("Failed to write to EEEPROM (err %d)", err);
      goto cleanup;
    }

    to_send -= count;
    buf_offset += count;
    count = MIN(to_send, count);
  }

cleanup:

  int err2 = eeprom_st_m24xxx_write_protect_set(dev, 1);
	if (err2) {
		LOG_ERR("failed to write-disable EEPROM (err %d)", err2);
	}
  k_mutex_unlock(&data->mtx);

  return err;
}

static size_t eeprom_st_m24xxx_size(const struct device *dev)
{
    return 0;
}

static int eeprom_st_m24xxx_init(const struct device *dev)
{
  const struct eeprom_st_m24xxx_config *config = dev->config;
  struct eeprom_st_m24xxx_data *data = dev->data;

  k_mutex_init(&data->mtx);
  k_sem_init(&data->lock, 1, 1);

  LOG_INF("Init eeprom");

  if (!i2c_is_ready_dt(&config->i2c)) {
    LOG_ERR("i2c bus device not ready");
    return -EINVAL;
  }
  
  if (config->wp_gpio.port) {
    LOG_INF("Config gpio");
		if (!gpio_is_ready_dt(&config->wp_gpio)) {
			LOG_ERR("wp gpio device not ready");
			return -EINVAL;
		}

		int err = gpio_pin_configure_dt(&config->wp_gpio, GPIO_OUTPUT_ACTIVE);

		if (err) {
			LOG_ERR("failed to configure WP GPIO pin (err %d)", err);
			return err;
		}
	}

  k_timer_init(&data->timer, eeprom_st_m24xxx_write_cycle_expire, NULL);

  k_timer_user_data_set(&data->timer, (void *) dev);

  return 0;
}

static DEVICE_API(eeprom, eeprom_st_m24xxx_api) = {
	.read = eeprom_st_m24xxx_read,
	.write = eeprom_st_m24xxx_write,
	.size = eeprom_st_m24xxx_size,
};

#define EEPROM_ST_MEM24XXX_DEFINE(n) \
	static const struct eeprom_st_m24xxx_config eeprom_m24xxx_config_##n = { \
		.i2c = I2C_DT_SPEC_INST_GET(n), \
		.size = DT_INST_PROP(n, size), \
		.readonly = DT_INST_PROP(n, read_only), \
    IF_ENABLED(DT_NODE_HAS_PROP(id, wp_gpios),			\
		   (.wp_gpio = GPIO_DT_SPEC_GET(id, wp_gpios),)) \
	}; \
	static struct eeprom_st_m24xxx_data eeprom_m24xxx_data_##n; \
	DEVICE_DT_INST_DEFINE(n, eeprom_st_m24xxx_init, \
			    NULL, &eeprom_m24xxx_data_##n, \
			    &eeprom_m24xxx_config_##n, POST_KERNEL, \
			    CONFIG_EEPROM_INIT_PRIORITY, \
			    &eeprom_st_m24xxx_api)

DT_INST_FOREACH_STATUS_OKAY(EEPROM_ST_MEM24XXX_DEFINE);