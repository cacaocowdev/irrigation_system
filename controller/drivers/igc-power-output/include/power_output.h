#ifndef __IGC_POWER_OUTPUT_H__
#define __IGC_POWER_OUTPUT_H__

#include <zephyr/device.h>
#include <stdbool.h>

void power_output_set(const struct device *dev, int value);
void power_output_toggle(const struct device *dev);
uint32_t power_output_get_resistance(const struct device *dev);
int power_output_read(const struct device *dev, uint32_t *value);
int power_output_get_num();
bool power_output_is_sensing(const struct device *dev);
int power_output_get_by_idx(int idx, const struct device **dev);
#endif