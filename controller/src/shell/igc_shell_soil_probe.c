#include <zephyr/shell/shell.h>
#include <zephyr/sys/util.h>
#include <stdlib.h>
#include "soil_probe.h"
#include "igc_shell_common.h"

int cmd_soil_probe_list(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "List of soil probes");
  return 0;
}

int cmd_soil_probe_discover(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "Discover soil probes...");
  int err = soil_probe_discover();
  if (err)
  {
    shell_error(sh, "Failed to discover soil probes: %d", err);
    return 0;
  }

  struct soil_probe_t *soil_probes[5];
  size_t len;
  size_t offset = 0;
  shell_print(sh, "Soil probes:");
  do {
    len = 5;
    err = soil_probe_list(&soil_probes, &len, offset);
    if (err)
    {
      shell_error(sh, "Failed to iterate over soil probes: %d", err);
      return 0;
    }
    offset += len;

    for (int i = 0; i < len; i++)
    {
      shell_print(sh, "ID = 0x%02x, available = %d", soil_probes[i]->id, soil_probes[i]->available);

    }
  } while (len);
  return 0;
}

int cmd_soil_probe_read(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "Reading soil probe %s", argv[1]);

  uint8_t addr;
  int err = parseInt(argv[1], &addr);

  if (err)
  {
    shell_error(sh, "Could not read address: %s", argv[1]);
    return 0;
  }
  uint16_t measurement;
  err = soil_probe_read_by_id(addr, &measurement);
  if (!err)
  {
    shell_print(sh, "Soil probe %02x measurement: %d", addr, measurement);
  }
  else
  {
    shell_error(sh, "Could not read soil probe: %d", err);
  }
  return 0;
}

int cmd_soil_probe_start(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "Starting measurement on soil probe %s", argv[1]);

  uint8_t addr;
  int err = parseInt(argv[1], &addr);

  if (err)
  {
    shell_error(sh, "Could not read address: %s", argv[1]);
    return 0;
  }

  struct soil_probe_t *soil_probe;
  err = soil_probe_get_by_id(addr, &soil_probe);
  if (err)
  {
    shell_error(sh, "Could not find soil probe with address: 0x%2x", addr);
    return 0;
  }

  if (soil_probe_start_measurement(soil_probe))
  {
    shell_error(sh, "Failed to start measurement of soil probe 0x%02x", addr);
  }

  return 0;
}


SHELL_STATIC_SUBCMD_SET_CREATE(sub_cmd_sprobe,
  SHELL_CMD_ARG(list, NULL, "List all soil_probes", cmd_soil_probe_list, 1, 0),
  SHELL_CMD_ARG(discover, NULL, "Discover soil probes", cmd_soil_probe_discover, 1, 0),
  SHELL_CMD_ARG(read, NULL, "Read soil probe measurement", cmd_soil_probe_read, 2, 0),
  SHELL_CMD_ARG(start, NULL, "Start soil probe measurement", cmd_soil_probe_start, 2, 0),
  SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(sprobe, &sub_cmd_sprobe, "Soil probe control", NULL);