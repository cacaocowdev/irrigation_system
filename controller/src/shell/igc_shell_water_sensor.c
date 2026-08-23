#include <zephyr/shell/shell.h>
#include <zephyr/sys/util.h>
#include <stdlib.h>
#include "igc_shell_common.h"
#include "water_level_sensor.h"



int cmd_water_sensor_create(const struct shell *sh, size_t argc, char **argv)
{
  // Parse water sensor id
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  if (id >= 4)
  {
    shell_error(sh, "ID has to be between 0 and 3, provided: %s", argv[1]);
    return 0;
  }

  err = water_level_sensor_create(id, NULL);

  if (err)
  {
    shell_error(sh, "Could not create water level sensor, err: %d", err);
    return 0;
  }

  return 0;

  return 0;
}


int cmd_water_sensor_save(const struct shell *sh, size_t argc, char **argv)
{
  // Parse water sensor id
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  if (id >= 4)
  {
    shell_error(sh, "ID has to be between 0 and 3, provided: %s", argv[1]);
    return 0;
  }

  struct water_level_sensor_t *p = water_level_sensor_get_by_id(id);
  if (p == NULL)
  {
    shell_error(sh, "Could not find water sensor with id: %d", id);
    return 0;
  }

  err = water_level_sensor_save(p);
  ASSERT_SHELL_ERROR("Could not save water sensor");
  
  return 0;
}

int cmd_water_sensor_load(const struct shell *sh, size_t argc, char **argv)
{
  // Parse water sensor id
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  if (id >= 4)
  {
    shell_error(sh, "ID has to be between 0 and 3, provided: %s", argv[1]);
    return 0;
  }

  bool reload = false;
  if (argc == 3)
  {
    if (strcmp(argv[2], "true") == 0)
    {
      reload = true;
    }
    else if (strcmp(argv[2], "false") != 0)
    {
      shell_error(sh, "Invalid parameter for reload: %s", argv[2]);
      return 0;
    }
  }

  err = water_level_sensor_load(id, NULL, reload);
  ASSERT_SHELL_ERROR("Failed to load pump(%d), err = %d", id, err);

  return 0;
}

int cmd_water_sensor_remove(const struct shell *sh, size_t argc, char **argv)
{
  // Parse pump id
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  if (id >= 4)
  {
    shell_error(sh, "ID has to be between 0 and 3, provided: %s", argv[1]);
    return 0;
  }

  struct water_level_sensor_t * sensor = water_level_sensor_get_by_id(id);
  if (sensor == NULL)
  {
    shell_error(sh, "Water level sensor not created");
    return 0;
  }

  err = water_level_sensor_remove(sensor);
  if (err)
  {
    shell_error(sh, "Could not remove water level sensor");
    return 0;
  }

  return 0;
}

int cmd_water_sensor_delete(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  err = water_level_sensor_delete(id);
  ASSERT_SHELL_ERROR("Failed to delete water level sensor(%d), err = %d", id, err);
  return 0;
}

int cmd_water_sensor_calibrate_save_empty(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  uint16_t empty;
  if (argc == 3)
  {
    err = parseInt16(argv[2], &empty);
    ASSERT_SHELL_ERROR("Could not read empty: %s", argv[2]);
  }

   return 0;
}

int cmd_water_sensor_calibrate_save_full(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  uint16_t full;
  if (argc == 3)
  {
    err = parseInt16(argv[2], &full);
    ASSERT_SHELL_ERROR("Could not read full: %s", argv[2]);
  }

   return 0;
}

int cmd_water_sensor_read(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  struct water_level_sensor_t *sensor = water_level_sensor_get_by_id(id);

  if (sensor == NULL)
  {
    shell_error(sh, "Water level sensor not created");
    return 0;
  }

  uint32_t value;
  err = water_level_sensor_read(sensor, &value);
  ASSERT_SHELL_ERROR("Could not read sensor, err = %d", err);

  shell_print(sh, "Water level: %d", value);

  return 0;
}

int cmd_water_sensor_read_raw(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);
  return 0;
}

int cmd_water_sensor_print(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);
  
  struct water_level_sensor_t *sensor = water_level_sensor_get_by_id(id);
  if (sensor == NULL)
  {
    shell_error(sh, "Could not find water level sensor with id: %d", id);
    return 0;
  }

  shell_print(sh, "{\n\r"
                  "  \"power_output\": %d,\r\n"
                  "  \"calibrated\": %d,\r\n"
                  "  \"empty\": %d,\r\n"
                  "  \"full\": %d\r\n"
                  "}", sensor->power_output, sensor->calibrated, sensor->zero, sensor->max);

  return 0;
}


SHELL_STATIC_SUBCMD_SET_CREATE(sub_cmd_water_level_sensor,
  //SHELL_CMD_ARG(list, NULL, "List all water level sensors", cmd_water_sensor_list, 1, 0),
  SHELL_CMD_ARG(create, NULL, "Create new water level sensors", cmd_water_sensor_create, 2, 0),
  SHELL_CMD_ARG(show, NULL, "Create new water level sensors", cmd_water_sensor_print, 2, 0),
  SHELL_CMD_ARG(remove, NULL, "Remove water level sensors", cmd_water_sensor_remove, 2, 0),
  SHELL_CMD_ARG(save, NULL, "Save water level sensors to file", cmd_water_sensor_save, 2, 0),
  SHELL_CMD_ARG(load, NULL, "Load water level sensors from file", cmd_water_sensor_load, 2, 1),
  SHELL_CMD_ARG(delete, NULL, "Delete water level sensors from persistant memory", cmd_water_sensor_delete, 2, 0)
);

SHELL_CMD_REGISTER(water_level, &sub_cmd_water_level_sensor, "Water level sensor control", NULL);