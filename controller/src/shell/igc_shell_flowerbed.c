#include <zephyr/shell/shell.h>
#include <zephyr/sys/util.h>
#include <stdlib.h>
#include "flowerbed.h"
#include "igc_shell_common.h"

struct flowerbed_t *flowerbeds[4];

int cmd_flowerbed_list(const struct shell *sh, size_t argc, char **argv)
{
    shell_print(sh, "List of flowerbeds");
    return 0;
}

int cmd_flowerbed_show(const struct shell *sh, size_t argc, char **argv)
{
    shell_print(sh, "Show flowerbed");
    return 0;
}

int cmd_flowerbed_create(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "Create flowerbed");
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

  if (flowerbeds[id] != NULL)
  {
    shell_error(sh, "Flowerbed already created, provided: %s", argv[1]);
    return 0;
  }

  err = flowerbed_create(&flowerbeds[id]);

  if (err)
  {
    shell_error(sh, "Could not create flowerbed, err: %d", err);
    return 0;
  }
  
  return 0;
}

int cmd_flowerbed_remove(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "Remove flowerbed");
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

  if (flowerbeds[id] == NULL)
  {
    shell_error(sh, "Flowerbed not created");
    return 0;
  }
  
  err = flowerbed_remove(flowerbeds[id]);
  if (err)
  {
    shell_error(sh, "Could not remove flowerbed");
    return 0;
  }

  flowerbeds[id] = NULL;

  return 0;
}

int cmd_flowerbed_add_valve(const struct shell *sh, size_t argc, char **argv)
{
    shell_print(sh, "Flowerbed: Add valve");
    return 0;
}

int cmd_flowerbed_add_probe(const struct shell *sh, size_t argc, char **argv)
{
    shell_print(sh, "Flowerbed: Add soil probe");
    return 0;
}

int cmd_flowerbed_measure(const struct shell *sh, size_t argc, char **argv)
{
    shell_print(sh, "Flowerbed: Measure");
    return 0;
}

int cmd_flowerbed_setup(const struct shell *sh, size_t argc, char **argv)
{
    shell_print(sh, "Flowerbed: Setup");
    return 0;
}

int cmd_flowerbed_set_strategy(const struct shell *sh, size_t argc, char **argv)
{
    shell_print(sh, "Flowerbed: Set strategy");
    return 0;
}

int cmd_flowerbed_schedule(const struct shell *sh, size_t argc, char **argv)
{
    shell_print(sh, "Flowerbed: Schedule");
    return 0;
}



SHELL_STATIC_SUBCMD_SET_CREATE(sub_cmd_flowerbed,
  SHELL_CMD_ARG(list, NULL, "List all flowerbeds", cmd_flowerbed_list, 1, 0),
  SHELL_CMD_ARG(show, NULL, "Show flowerbed", cmd_flowerbed_show, 2, 0),
  SHELL_CMD_ARG(create, NULL, "Create flowerbed", cmd_flowerbed_create, 1, 0),
  SHELL_CMD_ARG(remove, NULL, "Remove flowerbed", cmd_flowerbed_remove, 2, 0),
  SHELL_CMD_ARG(add_valve, NULL, "Add add valve to flowerbed", cmd_flowerbed_add_valve, 4, 0),
  SHELL_CMD_ARG(add_probe, NULL, "Add soil probe for flowerbed", cmd_flowerbed_add_probe, 3, 0),
  SHELL_CMD_ARG(measure, NULL, "Measure soil humidity of flowerbed", cmd_flowerbed_measure, 2, 0),
  SHELL_CMD_ARG(setup, NULL, "Setup valves for flowerbed", cmd_flowerbed_setup, 2, 0),
  SHELL_CMD_ARG(set_strategy, NULL, "Set soil humidity strategy for flowerbed", cmd_flowerbed_set_strategy, 3, 0),
  SHELL_CMD_ARG(schedule, NULL, "Schedule flowerbed for watering", cmd_flowerbed_schedule, 4, 0),
  SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(flowerbed, &sub_cmd_flowerbed, "Flowerbed configuration", NULL);