#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/devicetree.h>
#include <zephyr/logging/log.h>
#include "power_board.h"

#define DT_DRV_COMPAT power_board

LOG_MODULE_REGISTER(power_board, CONFIG_IGC_POWER_BOARD_LOG_LEVEL);

struct igc_power_board_t
{
  struct gpio_dt_spec v12en;
  struct gpio_dt_spec v24en;
  struct gpio_dt_spec stats[2];
  struct gpio_dt_spec ch_term_en;
  struct gpio_dt_spec bat_bal_pwm;
  struct gpio_dt_spec bat_bal_en;
  struct gpio_dt_spec bat_sel_en;
  struct gpio_dt_spec bat_sel[3];
  struct adc_dt_spec battery_cell;
  struct adc_dt_spec battery_pack;
};


int power_board_select_battery(struct device *dev, int port)
{
  struct igc_power_board_t *config = (struct igc_power_board_t *)dev->config;
  for (int i = 0; i < (sizeof(config->bat_sel) / sizeof(struct gpio_dt_spec)); i++)
  {
    gpio_pin_set_dt(&config->bat_sel[i], port & (1 << i));
  }
  return 0;
}
int power_board_read_adc(struct device *dev, enum power_board_adc_port_t port, uint16_t *measurement)
{
  struct igc_power_board_t *config = (struct igc_power_board_t *)dev->config;
  int err;
  
  struct adc_dt_spec *adc_spec;
  switch (port)
  {
    case BATTERY_CELL:
      adc_spec = &config->battery_cell;
      break;
    case BATTERY_PACK:
      adc_spec = &config->battery_pack;
      break;
    default:
      return -1;
  }

  err = adc_channel_setup_dt(adc_spec);
  if (err)
  {
    return err;
  }

  uint16_t buf;
  struct adc_sequence adc_sequence = {
    .channels = 1 << adc_spec->channel_id,
    .buffer = &buf,
    .buffer_size = sizeof(buf),
    .calibrate = false,
    .options = NULL,
  };

  err = adc_read_dt(adc_spec, &adc_sequence);
  if (err)
  {
    return err;
  }

  *measurement = buf;

  return 0;
}
int power_board_balancer_enable(struct device *dev, bool state)
{
  struct igc_power_board_t *config = (struct igc_power_board_t *)dev->config;
  gpio_pin_set_dt(&config->bat_bal_en, state);
  return 0;
}
int power_board_rail_enable(struct device *dev, enum power_board_rail_t rail, bool state)
{
  struct igc_power_board_t *config = (struct igc_power_board_t *)dev->config;
  switch(rail)
  {
    case V12_RAIL:
    	gpio_pin_set_dt(&config->v12en, state);
      break;
    case V24_RAIL:
    	gpio_pin_set_dt(&config->v24en, state);
      break;
    default:
      return -1;
  }
  return 0;
}
int power_board_status(struct device *dev, struct power_board_status_t *status)
{
  struct igc_power_board_t *config = (struct igc_power_board_t *)dev->config;

  status->rail_v12 = !!gpio_pin_get_dt(&config->v12en);
  status->rail_v24 = !!gpio_pin_get_dt(&config->v24en);
  status->stats0 = !!gpio_pin_get_dt(&config->stats[0]);
  status->stats1 = !!gpio_pin_get_dt(&config->stats[1]);
  status->ch_term_en = !!gpio_pin_get_dt(&config->ch_term_en);
  status->bat_bal_en = !!gpio_pin_get_dt(&config->bat_bal_en);
  status->bat_sel_en = !!gpio_pin_get_dt(&config->bat_sel_en);
  status->bat_sel = 0;
  for (int i = 0; i < (sizeof(config->bat_sel) / sizeof(struct gpio_dt_spec)); i++)
  {
    status->bat_sel |= !!gpio_pin_get_dt(&config->bat_sel[i]) << i;
  }

  return 0;
}

int power_board_init(const struct device *dev)
{
  struct igc_power_board_t *config = (struct igc_power_board_t *)dev->config;

  if (gpio_is_ready_dt(&config->v12en))
  {
    return -1;
  }
  

  return 0;
}

#define IGC_POWER_BOARD_INIT(index) \
static const struct igc_power_board_t igc_power_board_config_##index = { \
    .v12en = GPIO_DT_SPEC_INST_GET(index, v12_en_gpios),   \
    .v24en = GPIO_DT_SPEC_INST_GET(index, v24_en_gpios),   \
    .stats = {  \
        GPIO_DT_SPEC_INST_GET_BY_IDX(index, stats_gpios, 0),   \
        GPIO_DT_SPEC_INST_GET_BY_IDX(index, stats_gpios, 1)    \
    }, \
    .ch_term_en = GPIO_DT_SPEC_INST_GET(index, ch_term_en_gpios),   \
    .bat_bal_pwm = GPIO_DT_SPEC_INST_GET(index, bat_bal_pwm_gpios),   \
    .bat_bal_en = GPIO_DT_SPEC_INST_GET(index, bat_bal_en_gpios),   \
    .bat_sel_en = GPIO_DT_SPEC_INST_GET(index, bat_sel_en_gpios),   \
    .bat_sel = {  \
        GPIO_DT_SPEC_INST_GET_BY_IDX(index, bat_sel_gpios, 0),   \
        GPIO_DT_SPEC_INST_GET_BY_IDX(index, bat_sel_gpios, 1),   \
        GPIO_DT_SPEC_INST_GET_BY_IDX(index, bat_sel_gpios, 2),   \
    }, \
    .battery_cell = ADC_DT_SPEC_INST_GET_BY_IDX(index, 0),  \
    .battery_pack = ADC_DT_SPEC_INST_GET_BY_IDX(index, 1),    \
}; \
DEVICE_DT_INST_DEFINE(index, &power_board_init, NULL, NULL, &igc_power_board_config_##index, POST_KERNEL, CONFIG_IGC_POWER_BOARD_INIT_PRIORITY, NULL);

DT_INST_FOREACH_STATUS_OKAY(IGC_POWER_BOARD_INIT);