#include <zephyr/logging/log.h>
#include <zephyr/modbus/modbus.h>

#include "igc_modbus.h"
#include "valve.h"

LOG_MODULE_REGISTER(igc_valve, CONFIG_IGC_VALVE_LOG_LEVEL);

static struct valve_t list[ADDRESS_RANGE_MAX - ADDRESS_RANGE_MIN + 1];

error_t valve_discover()
{
  int iface;
  
  int err;
  uint16_t holding_reg;

  modbus_get_client(&iface);

  for (int node = ADDRESS_RANGE_MIN; node <= ADDRESS_RANGE_MAX; node++)
  {
    int  idx = node - ADDRESS_RANGE_MIN;
    err = modbus_read_holding_regs(iface, node, INFO_REGISTER, &holding_reg, 1);
    if (!err)
    {
      uint16_t type = (holding_reg & 0xff00) >> 8;
      if (type == VALVE_DEVICE_ID && list[node - ADDRESS_RANGE_MIN].id == 0)
      {
        LOG_DBG("Found valve %d", node);
        list[idx].id = node;
        list[idx].positions = 4;
        list[idx].available = true;
      }
      else if (type == VALVE_DEVICE_ID)
      {
        list[idx].available = true;
      }
    }
    else
    {
      if (list[idx].id != 0)
      {
        LOG_ERR("Valve %d was no longer found", node);
        list[idx].available = false;
      }
    }
  }
  return 0;
}

error_t valve_list(struct valve_t **valves, size_t *len, size_t offset)
{
  int idx = 0;
  while (offset && idx < ADDRESS_RANGE)
  {
    if (list[idx].id != 0)
    {
      --offset;
    }
    ++idx;
  }

  int idx_t = 0;
  int cnt = *len;
  while (cnt && idx < ADDRESS_RANGE)
  {
    if (list[idx].id != 0)
    {
      valves[idx_t++] = &list[idx];
      --cnt;
    }
    ++idx;
  }

  *len = *len - cnt;
  return 0;
}

error_t valve_count(size_t *len)
{
  int count = 0;
  for (int i = 0; i < sizeof(list) / sizeof(struct valve_t); i++)
  {
    if (list[i].id != 0)
    {
      ++count;
    }
  }
  return 0;
}

error_t valve_get_by_id(uint16_t id, struct valve_t **valve)
{
  if (id < ADDRESS_RANGE_MIN || id > ADDRESS_RANGE_MAX)
  {
    return -2;
  }
  struct valve_t *_valve = &list[id-ADDRESS_RANGE_MIN];
  if (_valve->id == 0)
  {
    _valve = NULL;
  }

  if (!_valve)
  {
    LOG_ERR("No valve with id: %d found", id);
    return -1;
  }

  *valve = _valve;

  return 0;
}

error_t valve_read_by_id(uint16_t id, uint8_t *position)
{
  if (id < ADDRESS_RANGE_MIN || id > ADDRESS_RANGE_MAX)
  {
    return -2;
  }
  struct valve_t *valve = &list[id-ADDRESS_RANGE_MIN];
  if (valve->id == 0)
  {
    valve = NULL;
  }

  if (!valve)
  {
    LOG_ERR("No valve with id: %d found", id);
    return -1;
  }

  return valve_read(valve, position);
}

error_t valve_read(struct valve_t *valve, uint8_t *position)
{
  uint16_t holding_reg;
  int iface;
  int err;

  // Valiadte id?

  modbus_get_client(&iface);

  err = modbus_read_holding_regs(iface, valve->id, POSITION_REGISTER,&holding_reg, 1);

  if (err)
  {
    return err;
  }
  *position = 0xff & holding_reg;
  return 0;
}

error_t valve_status(struct valve_t *valve, struct valve_status_t *status)
{
  uint16_t holding_reg;
  int iface;
  int err;

  // Valiadte id?

  modbus_get_client(&iface);

  err = modbus_read_holding_regs(iface, valve->id, STATUS_REGISTER,&holding_reg, 1);

  if (err)
  {
    return err;
  }
  status->reg = holding_reg;
  return 0;
}

error_t valve_poll_status(struct valve_t *valve, uint16_t status_mask, uint16_t value, struct valve_status_t *status_out, k_timeout_t timeout)
{
  int err;
  bool satisfied = false;
  struct valve_status_t status;
  k_timepoint_t end = sys_timepoint_calc(timeout);
  do {
    err = valve_status(valve, &status);
    if (err)
    {
      LOG_ERR("Failed to poll status of valve 0x%02x, err: %d", valve->id, err);
      return -1;
    }
    if ((status.reg & status_mask) == value)
    {
      satisfied = true;
      break;
    }
    
    if (sys_timepoint_expired(end))
    {
      return -2;
    }

    k_timeout_t sleep = K_SECONDS(1);
    k_timeout_t max_sleep = sys_timepoint_timeout(end);

    k_sleep(sleep.ticks < max_sleep.ticks ? sleep : max_sleep);
  } while (!satisfied);

  if (status_out != NULL)
  {
    status_out->reg = status.reg;
  }
  return 0;
}

error_t valve_write_by_id(const uint16_t id, uint8_t position)
{
  if (id < ADDRESS_RANGE_MIN || id > ADDRESS_RANGE_MAX)
  {
    return -2;
  }
  struct valve_t *valve = &list[id-ADDRESS_RANGE_MIN];
  if (valve->id == 0)
  {
    valve = NULL;
  }

  if (!valve)
  {
    LOG_ERR("No valve with id: %d found", id);
    return -1;
  }

  return valve_write(valve, position);
}

error_t valve_write(struct valve_t *valve, uint8_t position)
{
  if (position >= valve->positions)
  {
    return -2;
  }
  int iface;
  modbus_get_client(&iface);
  return modbus_write_holding_reg(iface, valve->id, POSITION_REGISTER, position);
}

error_t valve_calibrate(struct valve_t * valve)
{
  int iface;
  modbus_get_client(&iface);
  return modbus_write_coil(iface, valve->id, CALIBRATION_COIL, true);
}

error_t valve_clear_motor_error(struct valve_t *valve)
{
  int iface;
  modbus_get_client(&iface);
  return modbus_write_coil(iface, valve->id, MOTOR_ERROR_COIL, true);
}

error_t valve_remove(struct valve_t *valve)
{
  if (valve->id < ADDRESS_RANGE_MIN || valve->id > ADDRESS_RANGE_MAX)
  {
    return -2;
  }

  memset(&list[valve->id-ADDRESS_RANGE_MIN], 0, sizeof(struct valve_t));

  return 0;
}

error_t valve_init(void)
{
  memset(list, 0, sizeof(list));
  return 0;
}

error_t valve_read_register(struct valve_t *valve, uint16_t reg, uint16_t *data)
{
  uint16_t holding_reg;
  int iface;
  int err;

  // Valiadte id?

  modbus_get_client(&iface);

  err = modbus_read_holding_regs(iface, valve->id, reg,&holding_reg, 1);

  if (err)
  {
    return err;
  }
  *data = holding_reg;
  return 0;
}

error_t valve_write_coil(struct valve_t *valve, uint16_t coil, bool data)
{
  int iface;
  modbus_get_client(&iface);
  return modbus_write_coil(iface, valve->id, coil, true);
}

error_t valve_write_register(struct valve_t *valve, uint16_t reg, uint16_t value)
{
  int iface;
  modbus_get_client(&iface);
  return modbus_write_holding_reg(iface, valve->id, reg, value);
}
