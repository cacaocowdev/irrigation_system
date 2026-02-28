#include "common.h"

#ifndef __IGC_SOIL_PROBE_H__
#define __IGC_SOIL_PROBE_H__

#define ADDRESS_RANGE_MIN 0x0f
#define ADDRESS_RANGE_MAX (0x0f + 16)
#define ADDRESS_RANGE (ADDRESS_RANGE_MAX - ADDRESS_RANGE_MIN + 1)
#define INFO_REGISTER 0x1
#define STATUS_REGISTER 0x2
#define MEASURE_COIL 0x1
#define MEASUREMENT_REGISTER 0x3

#define SOIL_PROBE_DEVICE_ID 0x01

struct soil_probe_t
{
  uint16_t id;
  bool available;
};

error_t soil_probe_discover(void);

error_t soil_probe_list(struct soil_probe_t **soil_probes, size_t *len, size_t offset);

error_t soil_probe_count(size_t *len);

error_t soil_probe_get_by_id(uint16_t id, struct soil_probe_t **soil_probe);

error_t soil_probe_start_measurement(struct soil_probe_t *soil_probe);

error_t soil_probe_read_by_id(uint16_t id, uint16_t *measurement);
error_t soil_probe_read(struct soil_probe_t *soil_probe, uint16_t *measurement);

error_t soil_probe_remove(struct soil_probe_t *soil_probe);

error_t soil_probe_normalize_measurement(struct soil_probe_t *soil_probe, uint16_t *measurement);

#endif // __IGC_SOIL_PROBE_H__