#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/fs/fs.h>
#include "power_output.h"
#include "water_level_sensor.h"

extern struct k_heap igc_heap;

LOG_MODULE_REGISTER(igc_water_level_sensor, CONFIG_IGC_FLOWERBED_LOG_LEVEL);

static sys_dlist_t sensor_list = SYS_DLIST_STATIC_INIT(&sensor_list);

#define WATER_LEVEL_TOP_LEVEL_DIRECTORY "wls"

static int wls_read_power_output(uint8_t po, uint32_t *v)
{
  const struct device *dev;
  int err = power_output_get_by_idx(po, &dev);
  if (err)
  {
    LOG_ERR("Power output does not exist");
    return err;
  }

  uint32_t readout = 0;
  err = power_output_read(dev, &readout);
  if (err)
  {
    LOG_ERR("Failed to read power output, err = %d", err);
    return err;
  } else {
    *v = readout;
  }

  return 0;
}

uint32_t wls_convert_measurement(struct water_level_sensor_t *sensor, uint32_t mv)
{
  const struct device *po;
  if (power_output_get_by_idx(sensor->power_output, &po)) {
    LOG_ERR("Failed to get power output with id = %d", sensor->power_output);
    return 0;
  }
  uint32_t resistance = power_output_get_resistance(po);
  uint32_t uv = mv * 1000;
  return uv / resistance;
}

struct water_level_sensor_t *water_level_sensor_get_by_id(uint8_t id)
{
  struct water_level_sensor_t * p_peek;
  SYS_DLIST_FOR_EACH_CONTAINER(&sensor_list, p_peek, node)
  {
    if (p_peek->power_output == id)
    {
      return p_peek;
    }
  }

  return NULL;
}

int water_level_sensor_read_raw(struct water_level_sensor_t *water_level_sensor, uint32_t *v)
{

  return 0;
}

int water_level_sensor_read(struct water_level_sensor_t *sensor, uint32_t *v)
{

  uint32_t m;
  int err = wls_read_power_output(sensor->power_output, &m);
  if (err)
  {
    return err;
  }

  uint16_t min = 4000;
  uint16_t max = 20000;
  
  m = wls_convert_measurement(sensor, m);
  if (m < min && m > max)
  {
    // Measurement below 4ma (4000µa) and above 20ma (20000µa)
    // on a 4-20ma device means its defective
    return -1;
  }

  m -= min;
  m *= 100;
  m /= (max-min);

  *v = m;

  return 0;
}

int water_level_sensor_create(uint8_t power_output_id, struct water_level_sensor_t **ret_sensor)
{
  
  int err;

  if (power_output_id >= power_output_get_num())
  {
    return -2;
  }

  err = water_level_sensor_load(power_output_id, NULL, true);
  if (err == 0)
  {
    return -3;
  }
  
  struct water_level_sensor_t *sensor = k_heap_alloc(&igc_heap, sizeof(struct water_level_sensor_t), K_NO_WAIT);
  if (sensor == NULL)
  {
    return -1;
  }

  sensor->power_output = power_output_id;

  sys_dlist_append(&sensor_list, &sensor->node);

  if (ret_sensor != NULL)
  {
    *ret_sensor = sensor;
  }

  return 0;
cleanup:
  k_heap_free(&igc_heap, sensor);
  return err;
}

int water_level_sensor_remove(struct water_level_sensor_t *sensor)
{
  int err;

  if (sensor == NULL)
  {
    return 0;
  }

  sys_dlist_remove(&sensor->node);

  k_heap_free(&igc_heap, sensor);

  return 0;
}

int water_level_sensor_save(struct water_level_sensor_t* sensor)
{
  char filename[32];
  int err = create_object_file_path(sensor->power_output, WATER_LEVEL_TOP_LEVEL_DIRECTORY"/", filename, sizeof(filename));
  if (err)
  {
    return err;
  }

  err = save_object(filename, sensor, sizeof(struct water_level_sensor_t), WATER_LEVEL_SENSOR_FILE_VERSION);
  if (err)
  {
    LOG_ERR("Failed to write water level sensor to file '%s', err = %d", filename, err);
    return -1;
  }

  return 0;
}
int water_level_sensor_load(uint8_t id, struct water_level_sensor_t** p, bool reload)
{
  struct water_level_sensor_t *_p = water_level_sensor_get_by_id(id);
  if (_p && !reload)
  {
    *p = _p;
    return 0;
  }

  struct water_level_sensor_t *sensor;

  int err = load_object_by_id(id, WATER_LEVEL_TOP_LEVEL_DIRECTORY"/", (void **) &sensor, sizeof(struct water_level_sensor_t), WATER_LEVEL_SENSOR_FILE_VERSION);
  if (err)
  {
    LOG_ERR("Failed to load water level sensor from file, err = %d", err);
    return -1;
  }

  if (p != NULL)
  {
    *p = sensor;
  }

  if (_p)
  {
    water_level_sensor_remove(_p);
  }

  sys_dlist_append(&sensor_list, &sensor->node);

  return 0;
}
int water_level_sensor_delete(uint8_t id)
{
  char filename[32];
  int err = create_object_file_path(id, WATER_LEVEL_TOP_LEVEL_DIRECTORY "/", filename, sizeof(filename));
  if (err)
  {
    return err;
  }
  err = fs_unlink(filename);
  return err;
}

int water_level_sensor_init_filesystem(void)
{
  char filename[32];
  create_object_dir_path(WATER_LEVEL_TOP_LEVEL_DIRECTORY, filename, sizeof(filename));

  int err = fs_mkdir(filename);
  if (!(err == 0 || err == -EEXIST))
  {
    LOG_ERR("Cannot open create directory '%s', err = %d", filename, err);
    return err;
  }
  return 0;
}