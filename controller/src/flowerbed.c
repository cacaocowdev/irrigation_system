#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include "flowerbed.h"
#include <zephyr/init.h>
#include <zephyr/fs/fs.h>
#include <string.h>

extern struct k_heap igc_heap;

LOG_MODULE_REGISTER(igc_flowerbed, CONFIG_IGC_FLOWERBED_LOG_LEVEL);

uint8_t idcount = 0;

static sys_dlist_t flowerbed_list = SYS_DLIST_STATIC_INIT(&flowerbed_list);

struct flowerbed_t *flowerbed_get_by_id(uint8_t id)
{
  struct flowerbed_t * f_peek;
  SYS_DLIST_FOR_EACH_CONTAINER(&flowerbed_list, f_peek, node)
  {
    if (f_peek->id == id)
    {
      return f_peek;
    }
  }

  return NULL;
}

int flowerbed_create(struct flowerbed_t **fb)
{
  if (fb == NULL)
  {
    return -3;
  }

  if (idcount == 0xff)
  {
    return -4;
  }

  struct flowerbed_t *flowerbed = k_heap_alloc(&igc_heap, sizeof(struct flowerbed_t), K_NO_WAIT);
  if (flowerbed == NULL)
  {
    return -1;
  }

  memset(flowerbed, 0, sizeof(struct flowerbed_t));
  flowerbed->id = idcount++;

  sys_dlist_append(&flowerbed_list, &flowerbed->node);

  for (int i = 0; i < FLOWERBED_VALVES_SIZE; i++)
  {
    flowerbed->valves[i].valve_id = 0xff;
  }
  for (int i = 0; i < FLOWERBED_PROBES_SIZE; i++)
  {
    flowerbed->soilprobes[i] = 0xff;
  }

  flowerbed->pump_id = 0xff;

  *fb = flowerbed;
  
  return 0;
}

int flowerbed_add_valve(struct flowerbed_t *fb, uint8_t valve, int8_t valve_pos)
{
  
  for (int i = 0; i < FLOWERBED_VALVES_SIZE; i++)
  {
    if (fb->valves[i].valve_id == valve)
    {
      fb->valves[i].position = valve_pos;
      return 0;
    }
  }
  for (int i = 0; i < FLOWERBED_VALVES_SIZE; i++)
  {
    if (fb->valves[i].valve_id == 0xff)
    {
      fb->valves[i].valve_id = valve;
      fb->valves[i].position = valve_pos;
      return 0;
    }
  }
  return -1;
}

int flowerbed_remove_valve(struct flowerbed_t *fb, uint8_t valve)
{
  for (int i = 0; i < FLOWERBED_VALVES_SIZE; i++)
  {
    if (fb->valves[i].valve_id == valve)
    {
      fb->valves[i].valve_id = 0xff;
    }
  }
  return 0;
}

int flowerbed_add_soil_probe(struct flowerbed_t *fb, uint8_t probe)
{
  for (int i = 0; i < FLOWERBED_PROBES_SIZE; i++)
  {
    if (fb->soilprobes[i] == probe)
    {
      return 0;
    }
  }
  for (int i = 0; i < FLOWERBED_PROBES_SIZE; i++)
  {
    if (fb->soilprobes[i] == 0xff)
    {
      fb->soilprobes[i] = probe;
      return 0;
    }
  }

  return -1;
}

int flowerbed_remove_soil_probe(struct flowerbed_t *fb, uint8_t probe)
{
  int i = 0;
  for ( ; i < FLOWERBED_PROBES_SIZE; i++)
  {
    if (fb->soilprobes[i] == probe)
    {
      fb->soilprobes[i] = 0xff;
    }
  }
  return 0;
}

int flowerbed_calculate_soil_readout(struct flowerbed_t *fb, uint16_t *measurements, size_t size, uint16_t *measurement)
{
  uint16_t result;
  if (!size)
  {
    return 1;
  }
  switch (fb->threshold_strategy)
  {
    case MIN:
      result = measurements[0];
      for (int i = 1; i < size; i++)
      {
        if (measurements[i] < result)
        {
          result = measurements[i];
        }
      }
      break;
    case MAX:
      result = measurements[0];
      for (int i = 1; i < size; i++)
      {
        if (measurements[i] > result)
        {
          result = measurements[i];
        }
      }
      break;
    case AVG:
    default:
      uint32_t sum = 0;
      for (int i = 0; i < size; i++)
      {
        sum += measurements[i];
      }
      result = sum / size;
      break;
  }
  *measurement = result;
  return 0;
}

int flowerbed_read_soil_humidity(struct flowerbed_t *fb, uint16_t *measurement)
{
  int err;
  uint8_t probe_count = 0;
  uint8_t probe_count_total = 0;
  struct soil_probe_t *probes[FLOWERBED_PROBES_SIZE];

  err = soil_probe_discover();
  if (err)
  {
    LOG_ERR("Could not discover soil probes, err: %d", err);
  }

  for (int i = 0; i < FLOWERBED_PROBES_SIZE; i++)
  {
    if (fb->soilprobes[i] == 0xff)
    {
      continue;
    }
    ++probe_count_total;

    struct soil_probe_t *probe = soil_probe_get_by_id(fb->soilprobes[i]);
    if (!probe)
    {
      LOG_ERR("Could not find soil probe for id 0x%02x", fb->soilprobes[i]);
      continue;
    }
    err = soil_probe_start_measurement(probe);
    if (err)
    {
      LOG_ERR("Could not start measurement for soil probe with id 0x%02x, err: %d", probe->id, err);
      continue;
    }
    probes[probe_count++] = probe;
  }

  if (probe_count_total == 0)
  {
    LOG_DBG("Flowerbed 0x%02x has no soil probes.", fb->id);
    return 1;
  }

  uint16_t measurements[FLOWERBED_PROBES_SIZE];
  uint8_t m_count = 0;
  if (probe_count == 0)
  {
    LOG_ERR("Could not read the state of any soil probe.");
    return -1;
  }

  struct soil_probe_status_t status;
  status.measuring = 1;
  for (int i = 0; i < probe_count; i++)
  {
    struct soil_probe_t *p = probes[i];
    err = soil_probe_poll_status(p, status.reg, 0, NULL, K_SECONDS(10));
    if (err)
    {
      LOG_ERR("Failed to poll soil probe 0x%02x after calibration, err: %d", p->id, err);
      return -4;
    }
    err = soil_probe_read(p, &measurements[m_count]);
    if (err)
    {
      LOG_ERR("Failed to read soil probe 0x%02x, err: %d", p->id, err);
      continue;
    }
    probes[m_count] = p;
    m_count++;
  }

  if (!probe_count)
  {
    LOG_ERR("Failed to successfully read any soil probe.");
    return -2;
  }

  for (int i = 0; i < m_count; i++)
  {
    soil_probe_normalize_measurement(probes[i], &measurements[i]);
  }

  return flowerbed_calculate_soil_readout(fb, measurements, m_count, measurement);
}

int flowerbed_prepare_valves(struct flowerbed_t *fb)
{
  LOG_INF("Preparing valves for flowerbed %d", fb->id);
  int err = valve_discover();
  if (err)
  {
    LOG_ERR("Could not discover valves, err: %d", err);
  }

  // Check if all necessary valves were discovered
  bool complete = true;
  for (uint16_t i = 0; i < FLOWERBED_VALVES_SIZE; i++)
  {
    uint16_t id = fb->valves[i].valve_id;
    if (fb->valves[i].valve_id != 0xff)
    {
      struct valve_t *v = valve_get_by_id(id);
      if (!v || !v->available)
      {
        complete = false;
        LOG_ERR("Valve 0x%02x required for flowerbed %d not available; available: %d", fb->valves[i].valve_id, fb->id, v->available);
      }
    }
  }

  if (!complete)
  {
    return -1;
  }

  struct valve_status_t status;
  for (uint16_t i = 0; i < FLOWERBED_VALVES_SIZE; i++)
  {
    uint16_t id = fb->valves[i].valve_id;
    if (fb->valves[i].valve_id != 0xff)
    {
      struct valve_t *v = valve_get_by_id(id);
      if (!v)
      {
        return -1;
      }

      err = valve_status(v, &status);
      if (err)
      {
        LOG_ERR("Could not read status of valve 0x%02x, err: %d", v->id, err);
        return -2;
      }

      if (status.motor_err)
      {
        LOG_ERR("Issue with valve 0x%02x motor detected", v->id);
        return -3;
      }

      if (!status.motor_calibrated)
      {
        err = valve_calibrate(v);
        if (err)
        {
          LOG_ERR("Failed to start calibration of valve 0x%02x, err: %d", v->id, err);
          return -3;
        }
        status.reg = 0;
        status.motor_calibrating = 1;

        err = valve_poll_status(v, status.reg, 0, &status, K_MINUTES(2));
        if (err)
        {
          LOG_ERR("Failed to polll valve 0x%02x after calibration, err: %d", v->id, err);
          return -4;
        }
        if (status.motor_err || !status.motor_calibrated)
        {
          LOG_ERR("Calibrating valve 0x%02x failed.", v->id);
          return -5;
        }
      }

      err = valve_write(v, fb->valves[i].position);
      if (err)
      {
        LOG_ERR("Setting valve 0x%02x to position %d failed, err: %d", v->id, fb->valves[i].position, err);
        return -6;
      }

      status.reg = 0;
      status.motor_running = 1;
      err = valve_poll_status(v, status.reg, 0, &status, K_MINUTES(1));
      if (err)
      {
        LOG_ERR("Failed to position valve 0x%02x, err: %d", v->id, err);
        return -7;
      }
    }
  }

  return 0;
}

int flowerbed_remove(struct flowerbed_t* fb)
{
  if (fb == NULL)
  {
    return -3;
  }

  sys_dlist_remove(&fb->node);

  k_heap_free(&igc_heap, fb);

  return 0;
}

int flowerbed_save(struct flowerbed_t* fb)
{
  struct fs_file_t zfp;
  fs_file_t_init(&zfp);

  char filename[32];
  int err = create_object_file_path(fb->id, "fb/", filename, sizeof(filename));
  if (err)
  {
    return err;
  }
  err = save_object(filename, fb, sizeof(struct flowerbed_t), FLOWERBED_FILE_VERSION);
  if (err)
  {
    LOG_ERR("Failed to write flowerbed to file '%s', err = %d", filename, err);
    return -1;
  }

  return 0;
}

int flowerbed_load(uint8_t id, struct flowerbed_t** fb, bool reload)
{
  struct flowerbed_t *_fb = flowerbed_get_by_id(id);
  if (_fb && !reload)
  {
    *fb = _fb;
    return 0;
  }

  struct flowerbed_t *flowerbed;

  int err = load_object_by_id(id, "fb/", (void **) &flowerbed, sizeof(struct flowerbed_t), FLOWERBED_FILE_VERSION);
  if (err)
  {
    LOG_ERR("Failed to load flowerbed from file, err = %d", err);
    return -1;
  }

  if (fb != NULL)
  {
    *fb = flowerbed;
  }

  if (_fb)
  {
    flowerbed_remove(_fb);
  }

  sys_dlist_append(&flowerbed_list, &flowerbed->node);

  return 0;
}

int flowerbed_delete(uint8_t id)
{
  char filename[32];
  int err = create_object_file_path(id, "fb/", filename, sizeof(filename));
  if (err)
  {
    return err;
  }
  err = fs_unlink(filename);
  return err;
}

extern struct fs_mount_t mp;
int flowerbed_restore_id_count(void)
{
  char filename[32];
  struct fs_dir_t zdp;

  fs_dir_t_init(&zdp);

  create_object_dir_path("fb", filename, sizeof(filename));

  int err = fs_mkdir(filename);
  if (!(err == 0 || err == -EEXIST))
  {
    LOG_ERR("Cannot create directory '%s', err = %d", filename, err);
    return err;
  }
  err = fs_opendir(&zdp, filename);
  if (err) {
    LOG_ERR("Cannot open flowerbed directory '%s', err = %d", filename, err);
    return err;
  }

  struct fs_dirent entry;

  uint8_t new_id = 0;

  fs_readdir(&zdp, &entry);
  while (entry.name[0] != '\0')
  {
    if (entry.type == FS_DIR_ENTRY_FILE && strlen(entry.name) == 2)
    {
      uint8_t id;
      hex2bin(entry.name, 2, &id, 1);
      if (id > new_id)
      {
        new_id = id;
      }
    }

    fs_readdir(&zdp, &entry);
  }

  idcount = new_id + 1;

  return 0;
}

//SYS_INIT(flowerbed_restore_id_count, APPLICATION, 32);