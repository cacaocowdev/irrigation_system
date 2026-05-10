#include <zephyr/logging/log.h>
#include <zephyr/modbus/modbus.h>

#include "igc_modbus.h"
#include "valve.h"

LOG_MODULE_REGISTER(igc_valve, CONFIG_IGC_VALVE_LOG_LEVEL);

extern struct k_heap igc_heap;
static sys_dlist_t _valve_list = SYS_DLIST_STATIC_INIT(&_valve_list);

struct valve_t *valve_get_by_id(uint16_t id)
{
  struct valve_t * v_peek;
  SYS_DLIST_FOR_EACH_CONTAINER(&_valve_list, v_peek, node)
  {
    if (v_peek->id == id)
    {
      return v_peek;
    }
  }

  return NULL;
}

error_t valve_discover()
{
  int iface;
  
  int err;
  uint16_t holding_reg;

  modbus_get_client(&iface);

  for (int node = ADDRESS_RANGE_MIN; node <= ADDRESS_RANGE_MAX; node++)
  {
    err = modbus_read_holding_regs(iface, node, INFO_REGISTER, &holding_reg, 1);
    struct valve_t *v_peek = valve_get_by_id(node);
    
    if (!err)
    {
      uint16_t type = (holding_reg & 0xff00) >> 8;

      if (type == VALVE_DEVICE_ID && v_peek == NULL)
      {
        LOG_DBG("Found valve %d", node);
        v_peek = (struct valve_t *) k_heap_alloc(&igc_heap, sizeof(struct valve_t), K_NO_WAIT);
        if (v_peek != NULL)
        {
          v_peek->id = node;
          v_peek->positions = 4;
          v_peek->available = true;
          sys_dlist_append(&_valve_list, &v_peek->node);
        }
        else
        {
          LOG_ERR("Failed to allocate memory for new valve %d", node);
          continue;
        }
      }
      else if (type == VALVE_DEVICE_ID)
      {
        v_peek->available = true;
      }
    }
    else
    {
      if (v_peek != NULL)
      {
        LOG_ERR("Valve %d was no longer found", node);
        v_peek->available = false;
      }
    }
  }
  return 0;
}

error_t valve_list(struct valve_t **valves, size_t *len, size_t offset)
{
  sys_dnode_t *first = sys_dlist_get(&_valve_list);
  while (offset && first != NULL)
  {
    first = sys_dlist_peek_next(&_valve_list, first);
    --offset;
  }

  int cnt = *len;
  while (cnt && first != NULL)
  {
    valves[*len - cnt] = CONTAINER_OF(first, struct valve_t, node);
    first = sys_dlist_peek_next(&_valve_list, first);
    --cnt;
  }

  *len = *len - cnt;
  return 0;
}

error_t valve_count(size_t *len)
{
  *len = sys_dlist_len(&_valve_list);

  return 0;
}

error_t valve_read_by_id(uint16_t id, uint8_t *position)
{
  struct valve_t *valve = valve_get_by_id(id);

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

  if (valve == NULL)
  {
    return 1;
  }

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

  if (valve == NULL)
  {
     return 1;
  }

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

  if (valve == NULL)
  {
     return 1;
  }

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
  struct valve_t *valve = valve_get_by_id(id);

  if (!valve)
  {
    LOG_ERR("No valve with id: %d found", id);
    return -1;
  }

  return valve_write(valve, position);
}

error_t valve_write(struct valve_t *valve, uint8_t position)
{ 
  if (valve == NULL)
  {
     return 1;
  }
  if (position >= valve->positions)
  {
    return -2;
  }
  int iface;
  modbus_get_client(&iface);
  return modbus_write_holding_reg(iface, valve->id, POSITION_REGISTER, position);
}

error_t valve_calibrate(struct valve_t *valve)
{
  int iface;
  if (valve == NULL)
  {
     return 1;
  }
  modbus_get_client(&iface);
  return modbus_write_coil(iface, valve->id, CALIBRATION_COIL, true);
}

error_t valve_clear_motor_error(struct valve_t *valve)
{
  int iface;
    if (valve == NULL)
  {
     return 1;
  }
  modbus_get_client(&iface);
  return modbus_write_coil(iface, valve->id, MOTOR_ERROR_COIL, true);
}

error_t valve_remove(struct valve_t *valve)
{
  if (valve == NULL)
  {
     return 0;
  }

  sys_dlist_remove(&valve->node);

  k_heap_free(&igc_heap, valve);

  return 0;
}

error_t valve_init(void)
{
  return 0;
}

error_t valve_read_register(struct valve_t *valve, uint16_t reg, uint16_t *data)
{
  uint16_t holding_reg;
  int iface;
  int err;
  if (valve == NULL)
  {
     return 1;
  }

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
  if (valve == NULL)
  {
     return 1;
  }
  modbus_get_client(&iface);
  return modbus_write_coil(iface, valve->id, coil, true);
}

error_t valve_write_register(struct valve_t *valve, uint16_t reg, uint16_t value)
{
  int iface;
  if (valve == NULL)
  {
     return 1;
  }
  modbus_get_client(&iface);
  return modbus_write_holding_reg(iface, valve->id, reg, value);
}
