
#include <zephyr/logging/log.h>
#include <zephyr/modbus/modbus.h>

#include "igc_modbus.h"
#include "soil_probe.h"

LOG_MODULE_REGISTER(igc_soil_probe, CONFIG_IGC_SOIL_PROBE_LOG_LEVEL);

static struct soil_probe_t list[ADDRESS_RANGE_MAX - ADDRESS_RANGE_MIN + 1];

error_t soil_probe_discover()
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
      if (type == SOIL_PROBE_DEVICE_ID && list[node - ADDRESS_RANGE_MIN].id == 0)
      {
        LOG_DBG("Found soil_probe %d", node);
        list[idx].id = node;
        list[idx].available = true;
      }
      else if (type == 2)
      {
        list[idx].available = true;
      }
    }
    else
    {
      if (list[idx].id != 0)
      {
        LOG_ERR("Soil probe %d was no longer found", node);
        list[idx].available = false;
      }
    }
  }
  return 0;
}

error_t soil_probe_list(struct soil_probe_t **soil_probes, size_t *len, size_t offset)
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
      soil_probes[idx_t++] = &list[idx];
      --cnt;
    }
    ++idx;
  }

  *len = *len - cnt;
  return 0;
}

error_t soil_probe_count(size_t *len)
{
  int count = 0;
  for (int i = 0; i < sizeof(list) / sizeof(struct soil_probe_t); i++)
  {
    if (list[i].id != 0)
    {
      ++count;
    }
  }
  return 0;
}

error_t soil_probe_get_by_id(uint16_t id, struct soil_probe_t **soil_probe)
{
  if (id < ADDRESS_RANGE_MIN || id > ADDRESS_RANGE_MAX)
  {
    return -2;
  }
  struct soil_probe_t *_soil_probe = &list[id-ADDRESS_RANGE_MIN];
  if (_soil_probe->id == 0)
  {
    _soil_probe = NULL;
  }

  if (!_soil_probe)
  {
    LOG_ERR("No soil probe with id: %d found", id);
    return -1;
  }

  *soil_probe = _soil_probe;

  return 0;
}

error_t soil_probe_read_by_id(uint16_t id, uint16_t *measurement)
{
  if (id < ADDRESS_RANGE_MIN || id > ADDRESS_RANGE_MAX)
  {
    return -2;
  }
  struct soil_probe_t *soil_probe = &list[id-ADDRESS_RANGE_MIN];
  if (soil_probe->id == 0)
  {
    soil_probe = NULL;
  }

  if (!soil_probe)
  {
    LOG_ERR("No soil probe with id: %d found", id);
    return -1;
  }

  return soil_probe_read(soil_probe, measurement);
}

error_t soil_probe_read(struct soil_probe_t *soil_probe, uint16_t *measurement)
{
  uint16_t holding_reg;
  int iface;
  int err;

  // Valiadte id?

  modbus_get_client(&iface);

  err = modbus_read_holding_regs(iface, soil_probe->id, MEASUREMENT_REGISTER,&holding_reg, 1);

  if (err)
  {
    return err;
  }
  *measurement = holding_reg;
  return 0;
}

error_t soil_probe_start_measurement(struct soil_probe_t * soil_probe)
{
  int iface;
  modbus_get_client(&iface);
  return modbus_write_coil(iface, soil_probe->id, MEASURE_COIL, true);
}

error_t soil_probe_remove(struct soil_probe_t *soil_probe)
{
  if (soil_probe->id < ADDRESS_RANGE_MIN || soil_probe->id > ADDRESS_RANGE_MAX)
  {
    return -2;
  }

  memset(&list[soil_probe->id-ADDRESS_RANGE_MIN], 0, sizeof(struct soil_probe_t));

  return 0;
}

error_t soil_probe_normalize_measurement(struct soil_probe_t *soil_probe, uint16_t *measurement)
{
  
  return 0;
}

error_t soil_probe_init(void)
{
  memset(list, 0, sizeof(list));
  return 0;
}
