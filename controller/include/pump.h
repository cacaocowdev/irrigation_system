#ifndef __IGC_PUMP_H__
#define __IGC_PUMP_H__

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include "common.h"

#define PUMP_FILE_VERSION 1

#define PUMP_EVENT_STOP 1

struct pump_t {
    sys_dnode_t node;
    uint8_t power_output;
    struct k_sem sem;
    struct k_timer timer;
};

struct pump_t *pump_get_by_id(uint8_t id);
int pump_create(uint8_t power_output_id, struct pump_t **pump);
int pump_start(struct pump_t *pump, k_timeout_t duration);
int pump_stop(struct pump_t *pump);
int pump_wait(struct pump_t *pump, k_timeout_t timeout);
int pump_remove(struct pump_t *pump);
int pump_status(struct pump_t *pump, uint8_t *status);
int pump_save(struct pump_t* pump);
int pump_load(uint8_t id, struct pump_t** pump, bool reload);
int pump_delete(uint8_t id);
int pump_init_filesystem(void);

#endif