#ifndef __IGC_WATER_LEVE_SENSOR_H__
#define __IGC_WATER_LEVE_SENSOR_H__

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include "common.h"

#define WATER_LEVEL_SENSOR_FILE_VERSION 1

struct water_level_sensor_t {
    sys_dnode_t node;
    uint8_t power_output;
    bool calibrated;
    uint16_t zero;
    uint16_t max;
};

struct water_level_sensor_t *water_level_sensor_get_by_id(uint8_t id);
int water_level_sensor_create(uint8_t power_output_id, struct water_level_sensor_t **water_level_sensor);
int water_level_sensor_turn_on(struct water_level_sensor_t *water_level_sensor, k_timeout_t duration);
int water_level_sensor_turn_off(struct water_level_sensor_t *water_level_sensor);
int water_level_sensor_read(struct water_level_sensor_t *water_level_sensor, uint32_t *v);
int water_level_sensor_read_raw(struct water_level_sensor_t *water_level_sensor, uint32_t *v);
int water_level_sensor_remove(struct water_level_sensor_t *water_level_sensor);
int water_level_sensor_status(struct water_level_sensor_t *water_level_sensor, uint8_t *status);
int water_level_sensor_save(struct water_level_sensor_t* water_level_sensor);
int water_level_sensor_load(uint8_t id, struct water_level_sensor_t** water_level_sensor, bool reload);
int water_level_sensor_delete(uint8_t id);
int water_level_sensor_init_filesystem(void);

#endif