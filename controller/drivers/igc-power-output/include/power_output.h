#ifndef __IGC_POWER_OUTPUT_H__
#define __IGC_POWER_OUTPUT_H__


void power_output_set(const struct device *dev, int value);
void power_output_toggle(const struct device *dev);
int power_output_get_num();
int power_output_get_by_idx(int idx, const struct device **dev);
#endif