#ifndef __IGC_PUMP_H__
#define __IGC_PUMP_H__

#include <zephyr/kernel.h>
#include <zephyr/device.h>

struct pump_t {
    uint8_t power_output;
    struct k_sem sem;
    struct k_timer timer;
    const struct device *dev;
};

int pump_create(struct pump_t **pump, uint8_t power_output_id);
int pump_start(struct pump_t *pump, k_timeout_t duration);
int pump_stop(struct pump_t *pump);
int pump_remove(struct pump_t *pump);
int pump_status(struct pump_t *pump, uint8_t *status);

#endif