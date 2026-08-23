#include "common.h"

#ifndef __IGC_SOIL_PROBE_H__
#define __IGC_SOIL_PROBE_H__

#define SOIL_PROBE_ADDRESS_RANGE_MIN 0x1f
#define SOIL_PROBE_ADDRESS_RANGE_MAX (SOIL_PROBE_ADDRESS_RANGE_MIN + 16)
#define SOIL_PROBE_ADDRESS_RANGE (SOIL_PROBE_ADDRESS_RANGE_MAX - SOIL_PROBE_ADDRESS_RANGE_MIN + 1)

#define SOIL_PROBE_REGISTER_VERSION 0x01
#define SOIL_PROBE_REGISTER_STATUS 0x02
#define SOIL_PROBE_REGISTER_MEASUREMENT 0x03
#define SOIL_PROBE_REGISTER_SLEEP 0x04
#define SOIL_PROBE_COIL_MEASUREMENT 0x10

#define SOIL_PROBE_DEVICE_ID 0x02
#define SOIL_PROBE_VERSION 0x01

struct soil_probe_t
{
  sys_dnode_t node;
  uint16_t id;
  bool available;
};

struct soil_probe_status_t
{
  union
  {
    uint8_t reg;
    struct {
        unsigned modbus_rx : 1;
        unsigned modbus_rxing : 1;
        unsigned modbus_tx : 1;
        unsigned modbus_tx_err : 1;
        unsigned measuring: 1;
        unsigned sleep : 1;
        unsigned adc_rdy : 1;
        unsigned modbus_wue : 1;
    };
  };
};

error_t soil_probe_discover(void);

error_t soil_probe_list(struct soil_probe_t **soil_probes, size_t *len, size_t offset);

error_t soil_probe_count(size_t *len);

struct soil_probe_t *soil_probe_get_by_id(uint16_t id);

error_t soil_probe_start_measurement(struct soil_probe_t *soil_probe);
error_t soil_probe_status(struct soil_probe_t *soil_probe, struct soil_probe_status_t *status);
error_t soil_probe_poll_status(struct soil_probe_t *soil_probe, uint16_t status_mask, uint16_t value, struct soil_probe_status_t *status_out, k_timeout_t timeout);
error_t soil_probe_read_by_id(uint16_t id, uint16_t *measurement);
error_t soil_probe_read(struct soil_probe_t *soil_probe, uint16_t *measurement);

error_t soil_probe_remove(struct soil_probe_t *soil_probe);

error_t soil_probe_normalize_measurement(struct soil_probe_t *soil_probe, uint16_t *measurement);

error_t soil_probe_read_register(struct soil_probe_t *soil_probe, uint16_t reg, uint16_t *data);

#endif // __IGC_SOIL_PROBE_H__