
#include <zephyr/logging/log.h>
#include <zephyr/modbus/modbus.h>

#include "igc_modbus.h"
#include "soil_probe.h"

LOG_MODULE_REGISTER(igc_soil_probe, CONFIG_IGC_SOIL_PROBE_LOG_LEVEL);

extern struct k_heap igc_heap;
sys_dlist_t _soil_probe_list = SYS_DLIST_STATIC_INIT(&_soil_probe_list);

struct soil_probe_t *soil_probe_get_by_id(uint16_t id)
{
  struct soil_probe_t * sp_peek;
  SYS_DLIST_FOR_EACH_CONTAINER(&_soil_probe_list, sp_peek, node)
  {
    if (sp_peek->id == id)
    {
      return sp_peek;
    }
  }

  return NULL;
}

error_t soil_probe_discover()
{
  int iface;
  
  int err;
  uint16_t holding_reg;

  modbus_get_client(&iface);

  for (uint16_t node = SOIL_PROBE_ADDRESS_RANGE_MIN; node <= SOIL_PROBE_ADDRESS_RANGE_MAX; node++)
  {
    err = modbus_read_holding_regs(iface, node, SOIL_PROBE_REGISTER_VERSION, &holding_reg, 1);
    struct soil_probe_t *soil_probe = soil_probe_get_by_id(node);
    if (!err)
    {
      uint16_t type = (holding_reg & 0xff00) >> 8;
      if (type == SOIL_PROBE_DEVICE_ID && soil_probe == NULL)
      {
        LOG_INF("Found soil_probe %d", node);
        soil_probe = k_heap_alloc(&igc_heap, sizeof(struct soil_probe_t), K_NO_WAIT);
        if (!soil_probe)
        {
          LOG_ERR("Failed to allocate memory for new soil probe %d", node);
          continue;
        }
        soil_probe->id = node;
        soil_probe->available = true;
        sys_dlist_append(&_soil_probe_list, &soil_probe->node);
      }
      else if (type == SOIL_PROBE_DEVICE_ID)
      {
        LOG_INF("Updating soil_probe %d", node);
        soil_probe->available = true;
      }
    }
    else
    {
      if (soil_probe != NULL)
      {
        LOG_ERR("Soil probe %d was no longer found", node);
        soil_probe->available = false;
      }
    }
  }
  return 0;
}

error_t soil_probe_list(struct soil_probe_t **soil_probes, size_t *len, size_t offset)
{
  sys_dnode_t *first = sys_dlist_peek_head(&_soil_probe_list);
  while (offset && first != NULL)
  {
    first = sys_dlist_peek_next_no_check(&_soil_probe_list, first);
    --offset;
  }

  int cnt = *len;
  while (cnt && first != NULL)
  {
    soil_probes[*len - cnt] = CONTAINER_OF(first, struct soil_probe_t, node);
    first = sys_dlist_peek_next_no_check(&_soil_probe_list, first);
    --cnt;
  }

  *len = *len - cnt;
  return 0;
}

error_t soil_probe_count(size_t *len)
{
  *len = sys_dlist_len(&_soil_probe_list);

  return 0;
}

error_t soil_probe_read_by_id(uint16_t id, uint16_t *measurement)
{
  struct soil_probe_t *soil_probe = soil_probe_get_by_id(id);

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

  if (soil_probe == NULL)
  {
    return 1;
  }

  modbus_get_client(&iface);

  err = modbus_read_holding_regs(iface, soil_probe->id, SOIL_PROBE_REGISTER_MEASUREMENT,&holding_reg, 1);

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
  return modbus_write_coil(iface, soil_probe->id, SOIL_PROBE_COIL_MEASUREMENT, true);
}

error_t soil_probe_remove(struct soil_probe_t *soil_probe)
{
  if (soil_probe == NULL)
  {
    return 0;
  }

  sys_dlist_remove(&soil_probe->node);

  k_heap_free(&igc_heap, soil_probe);

  return 0;
}

error_t soil_probe_normalize_measurement(struct soil_probe_t *soil_probe, uint16_t *measurement)
{
  
  return 0;
}

error_t soil_probe_init(void)
{
  return 0;
}
