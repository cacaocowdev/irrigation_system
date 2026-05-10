#include <zephyr/shell/shell.h>
#include <zephyr/sys/util.h>
#include "igc_shell_common.h"
#include "power_output.h"
#include "pump.h"

struct pump_t *pumps[4];

int cmd_pump_list(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "%d power output(s) available", power_output_get_num());

  return 0;
}

int cmd_pump_create(const struct shell *sh, size_t argc, char **argv)
{
  // Parse pump id
  uint8_t id;
  int err = parseInt(argv[1], &id);
  if (err)
  {
    shell_error(sh, "Could not read id: %s", argv[1]);
    return 0;
  }

  if (id >= 4)
  {
    shell_error(sh, "ID has to be between 0 and 3, provided: %s", argv[1]);
    return 0;
  }

  if (pumps[id] != NULL)
  {
    shell_error(sh, "Pump already created, provided: %s", argv[1]);
    return 0;
  }

  err = pump_create(&pumps[id], id);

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
  if (err)
  {
    shell_error(sh, "Could not read id: %s", argv[1]);
    return 0;
  }

  if (id >= 4)
  {
    shell_error(sh, "ID has to be between 0 and 3, provided: %s", argv[1]);
    return 0;
  }

  if (pumps[id] == NULL)
  {
    shell_error(sh, "Pump not created");
    return 0;
  }

  err = pump_remove(pumps[id]);
  if (err)
  {
    shell_error(sh, "Could not remove pump");
    return 0;
  }

  pumps[id] = NULL;

  return 0;
}

int cmd_pump_start(const struct shell *sh, size_t argc, char **argv)
{
  // Parse pump id
  uint8_t id;
  int err = parseInt(argv[1], &id);
  if (err)
  {
    shell_error(sh, "Could not read id: %s", argv[1]);
    return 0;
  }

  // Parse pump running duration
  uint16_t duration;
  err = parseInt16(argv[2], &duration);
  if (err)
  {
    shell_error(sh, "Could not read duration: %s", argv[2]);
    return 0;
  }

  // Start pump
  err = pump_start(pumps[id], K_SECONDS(duration));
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
  if (err)
  {
    shell_error(sh, "Could not read id: %s", argv[1]);
    return 0;
  }

  // Stop pump
  err = pump_stop(pumps[id]);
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
  if (err)
  {
    shell_error(sh, "Could not read id: %s", argv[1]);
    return 0;
  }

  uint8_t status;
  err = pump_status(pumps[id], &status);
  if (err) {
    shell_error(sh, "Failed to read status");
    return 0;
  }
  shell_print(sh, "Running: %d", status);

  return 0;
}

void igc_shell_pump_init()
{
  for (int i = 0; i < sizeof(pumps) / sizeof(struct pump_t *); i++)
  {
    pumps[i] = NULL;
  }
}

SHELL_STATIC_SUBCMD_SET_CREATE(sub_cmd_pump,
  SHELL_CMD_ARG(list, NULL, "List all pumps", cmd_pump_list, 1, 0),
  SHELL_CMD_ARG(create, NULL, "Create new pump", cmd_pump_create, 2, 0),
  SHELL_CMD_ARG(remove, NULL, "Remove pump", cmd_pump_remove, 2, 0),
  SHELL_CMD_ARG(status, NULL, "Read pump status", cmd_pump_status, 2, 0),
  SHELL_CMD_ARG(start, NULL, "Start pump", cmd_pump_start, 3, 0),
  SHELL_CMD_ARG(stop, NULL, "Stop pump", cmd_pump_stop, 2, 0),
  SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(pump, &sub_cmd_pump, "Soil probe control", NULL);