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
};

int power_board_init(const struct device *dev)
{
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
}; \
DEVICE_DT_INST_DEFINE(index, &power_board_init, NULL, NULL, &igc_power_board_config_##index, POST_KERNEL, CONFIG_IGC_POWER_BOARD_INIT_PRIORITY, NULL);

DT_INST_FOREACH_STATUS_OKAY(IGC_POWER_BOARD_INIT);