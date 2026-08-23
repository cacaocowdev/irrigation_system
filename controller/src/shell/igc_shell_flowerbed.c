#include <zephyr/shell/shell.h>
#include <zephyr/sys/util.h>
#include <stdlib.h>
#include <stdbool.h>
#include "flowerbed.h"
#include "watering_manager.h"
#include "igc_shell_common.h"

int cmd_flowerbed_list(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "List of flowerbeds");
  return 0;
}

static char* threshold_strategy_to_str(enum threshold_strategy_t strategy)
{
  switch (strategy) {
    case MIN: return "MIN"; break;
    case MAX: return "MAX"; break;
    case AVG: return "AVG"; break;
    default: return "undefined";
  }
}

int cmd_flowerbed_show(const struct shell *sh, size_t argc, char **argv)
{
    
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  struct flowerbed_t *fb = flowerbed_get_by_id(id);
  if (fb == NULL)
  {
    shell_error(sh, "Could not find flowerbed with id: %d", id);
    return 0;
  }

  shell_print(sh, "{\n\r\tid: %d,\r\n\tpump_id: %d,\r\n\tpump_duration: %d\r\n\tsoilprobes: [", fb->id, fb->pump_id, fb->pump_duration);
  for (int i = 0; i < FLOWERBED_PROBES_SIZE; i++)
  {
    shell_print(sh, "0x%02x, ", fb->soilprobes[i]);
  }
  shell_print(sh, "],\n\r\tvalves: [");
  for (int i = 0; i < FLOWERBED_VALVES_SIZE; i++)
  {
    shell_print(sh, "(0x%02x, %d), ", fb->valves[i].valve_id, fb->valves[i].position);
  }
  shell_print(sh, "],\n\r\tthreshold_strategy: %s,\n\r\tthreshold: %d\n\r}\n\r", threshold_strategy_to_str(fb->threshold_strategy), fb->threshold);

  return 0;
}

int cmd_flowerbed_load(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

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

  err = flowerbed_load(id, NULL, reload);
  ASSERT_SHELL_ERROR("Failed to load flowerbed(%d), err = %d", id, err);

  return 0;
}

int cmd_flowerbed_save(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  struct flowerbed_t *fb = flowerbed_get_by_id(id);
  if (fb == NULL)
  {
    shell_error(sh, "Could not find flowerbed with id: %d", id);
    return 0;
  }

  err = flowerbed_save(fb);
  ASSERT_SHELL_ERROR("Could not save flowerbed");
  return 0;
}

int cmd_flowerbed_delete(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  err = flowerbed_delete(id);
  ASSERT_SHELL_ERROR("Failed to delete flowerbed(%d), err = %d", id, err);

  return 0;
}

int cmd_flowerbed_create(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "Create flowerbed");
  
  struct flowerbed_t *fb;

  int err = flowerbed_create(&fb);
  ASSERT_SHELL_ERROR("Could not create flowerbed, err: %d", err);

  shell_print(sh, "Created flowerbed with id = %d", fb->id);
  
  return 0;
}

int cmd_flowerbed_remove(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "Remove flowerbed");
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  struct flowerbed_t *fb = flowerbed_get_by_id(id);
  if (fb == NULL)
  {
    shell_error(sh, "Could not find flowerbed with id: %d", id);
    return 0;
  }
  
  err = flowerbed_remove(fb);
  ASSERT_SHELL_ERROR("Could not remove flowerbed(%d), err = %d", id, err);

  return 0;
}


int cmd_flowerbed_set_pump(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id, pump_id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  err = parseInt(argv[2], &pump_id);
  ASSERT_SHELL_ERROR("Could not read pump_id: %s", argv[2]);

  struct flowerbed_t *fb = flowerbed_get_by_id(id);
  if (fb == NULL)
  {
    shell_error(sh, "Could not find flowerbed with id: %d", id);
    return 0;
  }

  fb->pump_id = pump_id;

  return 0;
}


int cmd_flowerbed_set_pump_duration(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id;
  uint16_t duration;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  err = parseInt16(argv[2], &duration);
  ASSERT_SHELL_ERROR("Could not read duration: %s", argv[2]);

  struct flowerbed_t *fb = flowerbed_get_by_id(id);
  if (fb == NULL)
  {
    shell_error(sh, "Could not find flowerbed with id: %d", id);
    return 0;
  }

  fb->pump_duration = duration;

  return 0;
}

int cmd_flowerbed_add_valve(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id, valve_id, pos;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  err = parseInt(argv[2], &valve_id);
  ASSERT_SHELL_ERROR("Could not read valve_id: %s", argv[2]);

  err = parseInt(argv[3], &pos);
  ASSERT_SHELL_ERROR("Could not read position: %s", argv[3]);

  struct flowerbed_t *fb = flowerbed_get_by_id(id);
  if (fb == NULL)
  {
    shell_error(sh, "Could not find flowerbed with id: %d", id);
    return 0;
  }

  err = flowerbed_add_valve(fb, valve_id, pos);
  ASSERT_SHELL_ERROR("Could not add valve(%02x) to flowerbed(%d), err = %d", valve_id, id, err);

  return 0;
}

int cmd_flowerbed_remove_valve(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id, valve_id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  err = parseInt(argv[2], &valve_id);
  ASSERT_SHELL_ERROR("Could not read valve_id: %s", argv[2]);

  struct flowerbed_t *fb = flowerbed_get_by_id(id);
  if (fb == NULL)
  {
    shell_error(sh, "Could not find flowerbed with id: %d", id);
    return 0;
  }

  err = flowerbed_remove_valve(fb, valve_id);
  ASSERT_SHELL_ERROR("Could not remove valve(%02x) from flowerbed(%d), err = %d", id, valve_id, err);

  return 0;
}


int cmd_flowerbed_add_probe(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id, probe_id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  err = parseInt(argv[2], &probe_id);
  ASSERT_SHELL_ERROR("Could not read probe_id: %s", argv[2]);

  struct flowerbed_t *fb = flowerbed_get_by_id(id);
  if (fb == NULL)
  {
    shell_error(sh, "Could not find flowerbed with id: %d", id);
    return 0;
  }

  err = flowerbed_add_soil_probe(fb, probe_id);
  ASSERT_SHELL_ERROR("Could not add probe(%02x) to flowerbed(%d), err = %d", id, probe_id, err);
  
  return 0;
}


int cmd_flowerbed_remove_probe(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id, probe_id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  err = parseInt(argv[2], &probe_id);
  ASSERT_SHELL_ERROR("Could not read probe_id: %s", argv[2]);

  struct flowerbed_t *fb = flowerbed_get_by_id(id);
  if (fb == NULL)
  {
    shell_error(sh, "Could not find flowerbed with id: %d", id);
    return 0;
  }

  err = flowerbed_remove_soil_probe(fb, probe_id);
  ASSERT_SHELL_ERROR("Could not remove probe(%02x) from flowerbed(%d), err = %d", id, probe_id, err);
  
  return 0;
}

int cmd_flowerbed_measure(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  struct flowerbed_t *fb = flowerbed_get_by_id(id);
  if (fb == NULL)
  {
    shell_error(sh, "Could not find flowerbed with id: %d", id);
    return 0;
  }

  uint16_t measurement;
  err = flowerbed_read_soil_humidity(fb, &measurement);
  ASSERT_SHELL_ERROR("Could not read soil humidity, err = %d", err);
  
  shell_print(sh, "Soil humidity: %d", measurement);
  return 0;
}

int cmd_flowerbed_setup(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  struct flowerbed_t *fb = flowerbed_get_by_id(id);
  if (fb == NULL)
  {
    shell_error(sh, "Could not find flowerbed with id: %d", id);
    return 0;
  }

  err = flowerbed_prepare_valves(fb);
  ASSERT_SHELL_ERROR("Could not setup valves, err = %d", err);

  return 0;
}

int cmd_flowerbed_set_strategy(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  enum threshold_strategy_t strategy;

  struct flowerbed_t *fb = flowerbed_get_by_id(id);
  if (fb == NULL)
  {
    shell_error(sh, "Could not find flowerbed with id: %d", id);
    return 0;
  }

  if (argc == 2)
  {
    shell_print(sh, "Strategy: %s", threshold_strategy_to_str(fb->threshold_strategy));
    return 0;
  }

  if (strcmp(argv[2], "MAX") == 0)
  {
    strategy = MAX;
  }
  else if (strcmp(argv[2], "MIN") == 0)
  {
    strategy = MIN;
  }
  else if (strcmp(argv[2], "AVG") == 0)
  {
    strategy = AVG;
  }
  else
  {
    shell_error(sh, "Unknown threshold strategy '%s'", argv[2]);
    return 0;
  }

  fb->threshold_strategy = strategy;
  
  return 0;
}

int cmd_flowerbed_set_threshold(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  struct flowerbed_t *fb = flowerbed_get_by_id(id);
  if (fb == NULL)
  {
    shell_error(sh, "Could not find flowerbed with id: %d", id);
    return 0;
  }

  if (argc == 2)
  {
    shell_print(sh, "Threshold: %d", fb->threshold);
    return 0;
  }

  uint16_t threshold;
  err = parseInt16(argv[2], &threshold);
  ASSERT_SHELL_ERROR("Could not read threshold: %s", argv[2]);

  fb->threshold = threshold;
  
  return 0;
}

int cmd_flowerbed_schedule(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t id;
  int err = parseInt(argv[1], &id);
  ASSERT_SHELL_ERROR("Could not read id: %s", argv[1]);

  struct flowerbed_t *fb = flowerbed_get_by_id(id);
  if (fb == NULL)
  {
    shell_error(sh, "Could not find flowerbed with id: %d", id);
    return 0;
  }

  struct rtc_time time;
  err = sscanf(argv[2], "%d-%dT%d:%d:%dZ",
    &time.tm_mday,
    &time.tm_wday,
    &time.tm_hour,
    &time.tm_min,
    &time.tm_sec
  );

  if (err != 5)
  {
    shell_error(sh, "Could not parse input: %d", err);
    return 0;
  }

  uint16_t mask = getRtcTimeMask(&time);

  err = watering_manager_schedule(id, &time, mask, IRRIGATE, false);
  ASSERT_SHELL_ERROR("Could not schedule, err = %d", err);

  return 0;
}



SHELL_STATIC_SUBCMD_SET_CREATE(sub_cmd_flowerbed,
  SHELL_CMD_ARG(list, NULL, "List all flowerbeds", cmd_flowerbed_list, 1, 0),
  SHELL_CMD_ARG(show, NULL, "Show flowerbed", cmd_flowerbed_show, 2, 0),
  SHELL_CMD_ARG(create, NULL, "Create flowerbed", cmd_flowerbed_create, 1, 0),
  SHELL_CMD_ARG(remove, NULL, "Remove flowerbed from volatile memory", cmd_flowerbed_remove, 2, 0),
  SHELL_CMD_ARG(delete, NULL, "Delete flowerbed from persistent memory", cmd_flowerbed_delete, 2, 0),
  SHELL_CMD_ARG(load, NULL, "Load flowerbed from persistent memory", cmd_flowerbed_load, 2, 1),
  SHELL_CMD_ARG(save, NULL, "Save flowerbed to persistent memory", cmd_flowerbed_save, 2, 0),
  SHELL_CMD_ARG(set_pump, NULL, "Set pump for flowerbed", cmd_flowerbed_set_pump, 3, 0),
  SHELL_CMD_ARG(set_pump_duration, NULL, "Set duration for flowerbed", cmd_flowerbed_set_pump_duration, 3, 0),
  SHELL_CMD_ARG(add_valve, NULL, "Add valve to flowerbed", cmd_flowerbed_add_valve, 4, 0),
  SHELL_CMD_ARG(remove_valve, NULL, "Remove valve from flowerbed", cmd_flowerbed_remove_valve, 3, 0),
  SHELL_CMD_ARG(add_probe, NULL, "Add soil probe for flowerbed", cmd_flowerbed_add_probe, 3, 0),
  SHELL_CMD_ARG(remove_probe, NULL, "Remove soil probe from flowerbed", cmd_flowerbed_remove_probe, 3, 0),
  SHELL_CMD_ARG(measure, NULL, "Measure soil humidity of flowerbed", cmd_flowerbed_measure, 2, 0),
  SHELL_CMD_ARG(setup, NULL, "Setup valves for flowerbed", cmd_flowerbed_setup, 2, 0),
  SHELL_CMD_ARG(strategy, NULL, "Set soil humidity strategy for flowerbed", cmd_flowerbed_set_strategy, 2, 1),
  SHELL_CMD_ARG(threshold, NULL, "Set soil humidity limit for flowerbed", cmd_flowerbed_set_threshold, 2, 1),
  SHELL_CMD_ARG(schedule, NULL, "Schedule flowerbed for watering", cmd_flowerbed_schedule, 3, 0),
  SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(flowerbed, &sub_cmd_flowerbed, "Flowerbed configuration", NULL);