#include <zephyr/shell/shell.h>
#include <zephyr/sys/util.h>
#include <zephyr/device.h>
#include "igc_shell_common.h"
#include "power_output.h"
#include "pump.h"

int cmd_pump_list(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "%d power output(s) available", power_output_get_num());

  return 0;
}

int cmd_pump_save(const struct shell *sh, size_t argc, char **argv)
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

  struct pump_t *p = pump_get_by_id(id);
  if (p == NULL)
  {
    shell_error(sh, "Could not find pump with id: %d", id);
    return 0;
  }

  err = pump_save(p);
  ASSERT_SHELL_ERROR("Could not save pump");
  
  return 0;
}

int cmd_pump_load(const struct shell *sh, size_t argc, char **argv)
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

  err = pump_load(id, NULL, reload);
  ASSERT_SHELL_ERROR("Failed to load pump(%d), err = %d", id, err);

  return 0;
}

int cmd_pump_create(const struct shell *sh, size_t argc, char **argv)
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

  err = pump_create(id, NULL);

  if (err)
  {
    shell_error(sh, "Could not create pump, err: %d", err);
    return 0;
  }

  return 0;
}

int cmd_pump_remove(const struct shell *sh, size_t argc, char **argv)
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

  struct pump_t * pump = pump_get_by_id(id);
  if (pump == NULL)
  {
    shell_error(sh, "Pump not created");
    return 0;
  }

  err = pump_remove(pump);
  if (err)
  {
    shell_error(sh, "Could not remove pump");
    return 0;
  }

  return 0;
}

int cmd_pump_delete(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  err = pump_delete(id);
  ASSERT_SHELL_ERROR("Failed to delete pump(%d), err = %d", id, err);
  return 0;
}

int cmd_pump_start(const struct shell *sh, size_t argc, char **argv)
{
  // Parse pump id
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  // Parse pump running duration
  uint16_t duration;
  err = parseInt16(argv[2], &duration);
  if (err)
  {
    shell_error(sh, "Could not read duration: %s", argv[2]);
    return 0;
  }

  struct pump_t * pump = pump_get_by_id(id);
  if (pump == NULL)
  {
    shell_error(sh, "Pump not created");
    return 0;
  }

  // Start pump
  err = pump_start(pump, K_SECONDS(duration));
  if (err)
  {
    shell_error(sh, "Faild to start pump: %d", err);
    return 0;
  }

  return 0;
}

int cmd_pump_stop(const struct shell *sh, size_t argc, char **argv)
{
  // Parse pump id
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  struct pump_t * pump = pump_get_by_id(id);
  if (pump == NULL)
  {
    shell_error(sh, "Pump not created");
    return 0;
  }

  // Stop pump
  err = pump_stop(pump);
  if (err)
  {
    shell_error(sh, "Faild to stop pump: %d", err);
    return 0;
  }

  return 0;
}

int cmd_pump_status(const struct shell *sh, size_t argc, char **argv)
{
  // Parse pump id
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  struct pump_t * pump = pump_get_by_id(id);
  if (pump == NULL)
  {
    shell_error(sh, "Pump not created");
    return 0;
  }

  uint8_t status;
  err = pump_status(pump, &status);
  if (err) {
    shell_error(sh, "Failed to read status");
    return 0;
  }
  shell_print(sh, "Running: %d", status);

  return 0;
}

int cmd_pump_read(const struct shell *sh, size_t argc, char **argv)
{
  // Parse pump id
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);
  const struct device *dev;
  err = power_output_get_by_idx(id, &dev);
  ASSERT_SHELL_ERROR("Power output with id %d does not exist, err = %d", id, err);

  uint32_t readout = 0;
  err = power_output_read(dev, &readout);
  ASSERT_SHELL_ERROR("Could not read power output with id %d, err = %d", id, err);

  shell_print(sh, "Readout: %d", readout);
  return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(sub_cmd_pump,
  SHELL_CMD_ARG(list, NULL, "List all pumps", cmd_pump_list, 1, 0),
  SHELL_CMD_ARG(create, NULL, "Create new pump", cmd_pump_create, 2, 0),
  SHELL_CMD_ARG(remove, NULL, "Remove pump", cmd_pump_remove, 2, 0),
  SHELL_CMD_ARG(status, NULL, "Read pump status", cmd_pump_status, 2, 0),
  SHELL_CMD_ARG(start, NULL, "Start pump", cmd_pump_start, 3, 0),
  SHELL_CMD_ARG(stop, NULL, "Stop pump", cmd_pump_stop, 2, 0),
  SHELL_CMD_ARG(save, NULL, "Save pump to file", cmd_pump_save, 2, 0),
  SHELL_CMD_ARG(load, NULL, "Load pump from file", cmd_pump_load, 2, 1),
  SHELL_CMD_ARG(delete, NULL, "Delete pump from persistant memory", cmd_pump_delete, 2, 0),
  SHELL_CMD_ARG(read, NULL, "Read power output of pump", cmd_pump_read, 2, 0),
  SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(pump, &sub_cmd_pump, "Pump control", NULL);