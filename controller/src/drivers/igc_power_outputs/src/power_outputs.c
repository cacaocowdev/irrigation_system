#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#define DT_DRV_COMPAT igc_power_outputs

struct igc_power_output_t
{
  struct gpio_dt_spec gpio;
  struct adc_dt_spec adc_chan;
  bool is_sensing;
  uint32_t resistance;
};


#define IGC_POWER_OUTPUT_INIT(index) \
static const struct igc_power_output_##index = { \
    .gpio = ,   \
    .adc_chan = , \
    .is_sensing = , \
    .resistance = \
}; 

DT_INST_FOREACH_STATUS_OKAY(IGC_POWER_OUTPUT_INIT);

#define DT_OUTPUT_POWER_BY_IDX(node_id, prop, idx) DEVICE_DT_GET(node_id),
// TODO path
static const struct device *outputs[] = {
  DT_INST_FOREACH_STATUS_OKAY(DT_OUTPUT_POWER_BY_IDX, (,))
};