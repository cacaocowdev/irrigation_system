#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/devicetree.h>
#include <zephyr/logging/log.h>
#include "power_output.h"

#define DT_DRV_COMPAT power_output

LOG_MODULE_REGISTER(power_output, CONFIG_IGC_POWER_OUTPUT_LOG_LEVEL);

struct igc_power_output_t
{
  struct gpio_dt_spec gpio;
  struct adc_dt_spec adc_chan;
  bool is_sensing;
  uint32_t resistance;
};

#define DT_OUTPUT_POWER_BY_IDX(node_id) DEVICE_DT_INST_GET(node_id),
static const struct device *outputs[] = {
  DT_INST_FOREACH_STATUS_OKAY(DT_OUTPUT_POWER_BY_IDX)
};

void power_output_set(const struct device *dev, int value)
{
  const struct igc_power_output_t *cfg = dev->config;
  gpio_pin_set_dt(&cfg->gpio, value);
}

void power_output_toggle(const struct device *dev)
{
  const struct igc_power_output_t *cfg = dev->config;
  gpio_pin_toggle_dt(&cfg->gpio);
}

uint32_t power_output_get_resistance(const struct device *dev)
{
  const struct igc_power_output_t *cfg = dev->config;
  return cfg->resistance;
}

int power_output_read(const struct device *dev, uint32_t *value)
{
  const struct igc_power_output_t *cfg = dev->config;

  if (!cfg->is_sensing)
  {
    LOG_DBG("Cannot read from output that is not sensing");
    return -4;
  }

  uint32_t buf = 0;
	struct adc_sequence sequence = {
		.buffer = &buf,
		/* buffer size in bytes, not number of samples */
		.buffer_size = sizeof(buf)
	};

  adc_sequence_init_dt(&cfg->adc_chan, &sequence);

  int err = adc_read_dt(&cfg->adc_chan, &sequence);
	if (err < 0)
  {
    LOG_ERR("Failed to read from adc, err = %d", err);
	}

  if (adc_raw_to_millivolts_dt(&cfg->adc_chan, &buf))
  {
    LOG_WRN("No conversion performed.");
  }

  *value = buf;

  return 0;
}

int power_output_get_num()
{
  return sizeof(outputs) / sizeof(struct device*);
}

int power_output_get_by_idx(int idx, const struct device **dev)
{
  if (idx >= power_output_get_num())
  {
    return -1;
  }

  *dev = outputs[idx];
  return 0;
}

bool power_output_is_sensing(const struct device *dev)
{
  const struct igc_power_output_t *cfg = dev->config;
  return cfg->is_sensing;
}

int power_output_init(const struct device *dev)
{
  const struct igc_power_output_t *cfg = dev->config;
  gpio_pin_configure_dt(&cfg->gpio, GPIO_OUTPUT_LOW);

  if (!adc_is_ready_dt(&cfg->adc_chan))
  {
    LOG_DBG("ADC for output is not ready: %s", dev->name);
    return -1;
  }
  
  int err = adc_channel_setup_dt(&cfg->adc_chan);
  if (err)
  {
    LOG_ERR("Could not setup adc channel for %s", dev->name);
  }

  return 0;
}


#define IGC_POWER_OUTPUT_INIT(index) \
static const struct igc_power_output_t igc_power_output_config_##index = { \
    .gpio = GPIO_DT_SPEC_INST_GET(index, toggle_gpios),   \
    .is_sensing = DT_INST_PROP(index, is_sensing), \
    .resistance = DT_INST_PROP(index, resistance), \
    COND_CODE_1(DT_INST_PROP(index, is_sensing), (.adc_chan = ADC_DT_SPEC_INST_GET(index)), ()) \
}; \
DEVICE_DT_INST_DEFINE(index, &power_output_init, NULL, NULL, &igc_power_output_config_##index, POST_KERNEL, CONFIG_IGC_POWER_OUTPUT_INIT_PRIORITY, NULL);

DT_INST_FOREACH_STATUS_OKAY(IGC_POWER_OUTPUT_INIT);