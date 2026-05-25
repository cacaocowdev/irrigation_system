#ifndef __IGC_VALVE_H__
#define __IGC_VALVE_H__

#include "common.h"

#define ADDRESS_RANGE_MIN 0x0f
#define ADDRESS_RANGE_MAX (0x0f + 16)
#define ADDRESS_RANGE (ADDRESS_RANGE_MAX - ADDRESS_RANGE_MIN + 1)
#define VALVE_REGISTER_INFO 0x1
#define VALVE_REGISTER_POSITION 0x2
#define VALVE_REGISTER_QUARTER_TURN_TIME 0x2
#define VALVE_REGISTER_CALIBRATE 0x4
#define VALVE_REGISTER_CALIBRATION 0x5
#define VALVE_REGISTER_STATUS 0x6
#define VALVE_REGISTER_RESET_MOTOR_ERROR 0x7

#define VALVE_DEVICE_ID 0x1

struct valve_t
{
  sys_dnode_t node;
  uint16_t id;
  uint8_t positions;
  bool available;
};

#define VALVE_STAT_MOTOR_CALIBRATED_POSN 9
#define VALVE_STAT_MOTOR_CALIBRATED_MASK BIT(VALVE_STAT_MOTOR_CALIBRATED_POSN)

struct valve_status_t {
  union
  {
    uint16_t reg;
    struct {
        unsigned modbus_rx : 1;
        unsigned modbus_tx : 1;
        unsigned modbus_tx_err : 1;
        unsigned motor_running : 1;
        unsigned motor_calibrating : 1;
        unsigned addr_rdy : 1;
        unsigned motor_err : 1;
        unsigned motor_calibrated : 1;
        unsigned modbus_rxing : 1;
        unsigned modbus_wue : 1;
    };
  };
};

error_t valve_discover(void);

error_t valve_list(struct valve_t **valves, size_t *len, size_t offset);

error_t valve_count(size_t *len);

struct valve_t *valve_get_by_id(uint16_t id);

error_t valve_calibrate(struct valve_t * valve);

error_t valve_status(struct valve_t * valve, struct valve_status_t * status);

error_t valve_read_by_id(uint16_t id, uint8_t *position);
error_t valve_read(struct valve_t *valve, uint8_t *position);

error_t valve_write_by_id(uint16_t id, uint8_t position);

error_t valve_write(struct valve_t *valve, uint8_t position);

error_t valve_clear_motor_error(struct valve_t *valve);

error_t valve_remove(struct valve_t *valve);

error_t valve_read_register(struct valve_t *valve, uint16_t reg, uint16_t *data);
error_t valve_write_coil(struct valve_t *valve, uint16_t reg, bool data);
error_t valve_write_register(struct valve_t *valve, uint16_t reg, uint16_t value);

error_t valve_poll_status(struct valve_t *valve, uint16_t status_mask, uint16_t value, struct valve_status_t *status_out, k_timeout_t timeout);

#endif // __IGC_VALVE_H__