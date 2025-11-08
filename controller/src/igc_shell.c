#include <zephyr/shell/shell.h>
#include <zephyr/sys/util.h>
#include <zephyr/drivers/rtc.h>
#include <stdlib.h>
#include "valve.h"
#include "soil_probe.h"
#include "igc_rtc.h"

error_t parseInt(char *start, uint8_t *value)
{
  errno = 0;
  *value = strtol(start, NULL, 0) & 0xFF;
  if (errno)
  {
    return -1;
  }
  return 0;
}

error_t parseInt16(char *start, uint16_t *value)
{
  errno = 0;
  *value = strtol(start, NULL, 0) & 0xFFFF;
  if (errno)
  {
    return -1;
  }
  return 0;
}

int shell_hello_world(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "Hello World!");
  return 0;
}

int cmd_valve_list(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "List of valves");
  return 0;
}

int cmd_valve_discover(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "Discover valves...");
  int err = valve_discover();
  if (err)
  {
    shell_error(sh, "Failed to discover valves: %d", err);
    return 0;
  }

  struct valve_t *valves[5];
  size_t len;
  size_t offset = 0;
  shell_print(sh, "Valves:");
  do {
    len = 5;
    err = valve_list(&valves, &len, offset);
    if (err)
    {
      shell_error(sh, "Failed to iterate over valves: %d", err);
      return 0;
    }
    offset += len;

    for (int i = 0; i < len; i++)
    {
      shell_print(sh, "ID = 0x%02x, positions = %d, available = %d", valves[i]->id, valves[i]->positions, valves[i]->available);
    }
  } while (len);
  return 0;
}

int cmd_valve_calibrate(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "Writing positon to valve %s", argv[1]);

  uint8_t addr;
  int err = parseInt(argv[1], &addr);

  if (err)
  {
    shell_error(sh, "Could not read address: %s", argv[1]);
    return 0;
  }

  struct valve_t *valve;
  err = valve_get_by_id(addr, &valve);
  if (err)
  {
    shell_error(sh, "Could not find valve with address: 0x%2x", addr);
    return 0;
  }

  err = valve_calibrate(valve);
  if (err)
  {
    shell_error(sh, "Could not start calibrating valve 0x%02x: %d", addr, err);
  }

  return 0;
}

int cmd_valve_status(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "Reading valve %s", argv[1]);

  uint8_t addr;
  int err = parseInt(argv[1], &addr);

  if (err)
  {
    shell_error(sh, "Could not read address: %s", argv[1]);
    return 0;
  }

  struct valve_t *valve;
  err = valve_get_by_id(addr, &valve);
  if (err)
  {
    shell_error(sh, "Could not find valve with address: 0x%2x", addr);
    return 0;
  }

  struct valve_status_t status;
  err = valve_status(valve, &status);
  if (err)
  {
    shell_error(sh, "Could not read valve: %d", err);
    return 0;
  }

  shell_print(sh, "Valve 0x%02x status\r\n"
                  "modbus_rx: %d\r\n" 
                  "modbus_tx: %d\r\n" 
                  "modbus_tx_err: %d\r\n"
                  "motor_running: %d\r\n"
                  "addr_rdy: %d\r\n"
                  "motor_err: %d\r\n"
                  "modbus_rxing: %d\r\n"
                  "modbus_wue: %d\r\n"
                  "motor_calibrating: %d\r\n"
                  "status: %02x", addr,
                  status.modbus_rx, status.modbus_tx, status.modbus_tx_err,
                  status.motor_running, status.addr_rdy, status.motor_err,
                  status.modbus_rxing, status.modbus_wue, status.motor_calibrating,
                  status.reg);

  return 0;
}

int cmd_valve_clear_error(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "Clearing error on valve %s", argv[1]);

  uint8_t addr;
  int err = parseInt(argv[1], &addr);

  if (err)
  {
    shell_error(sh, "Could not read address: %s", argv[1]);
    return 0;
  }

  struct valve_t *valve;
  err = valve_get_by_id(addr, &valve);
  if (err)
  {
    shell_error(sh, "Could not find valve with address: 0x%2x", addr);
    return 0;
  }

  err = valve_clear_motor_error(valve);
  if (err)
  {
    shell_error(sh, "Could not clear error: %d", err);
    return 0;
  }

  return 0;
}

int cmd_valve_read(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "Reading valve %s", argv[1]);

  uint8_t addr;
  int err = parseInt(argv[1], &addr);

  if (err)
  {
    shell_error(sh, "Could not read address: %s", argv[1]);
    return 0;
  }
  uint8_t position;
  err = valve_read_by_id(addr, &position);
  if (err)
  {
    shell_error(sh, "Could not read valve: %d", err);
    return 0;
  }
  shell_print(sh, "Valve %x position: %d", addr, position);
  return 0;
}

int cmd_valve_write(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "Writing positon to valve %s", argv[1]);

  uint8_t addr;
  int err = parseInt(argv[1], &addr);

  if (err)
  {
    shell_error(sh, "Could not read address: %s", argv[1]);
    return 0;
  }

  uint8_t position;
  err = parseInt(argv[2], &position);
  if (err)
  {
    shell_error(sh, "Could not read position: %s", argv[2]);
    return 0;
  }

  if (valve_write_by_id(addr, position))
  {
    shell_error(sh, "Failed to write position %d to valve 0x%02x", position, addr);
  }

  return 0;
}

int cmd_valve_parse(const struct shell *sh, char *argv, struct valve_t **valve)
{
  uint8_t addr;
  int err = parseInt(argv, &addr);

  if (err)
  {
    shell_error(sh, "Could not read address: %s", argv);
    return -1;
  }

  struct valve_t *_valve;
  err = valve_get_by_id(addr, &_valve);
  if (err)
  {
    shell_error(sh, "Could not find valve with address: 0x%2x", addr);
    return -1;
  }

  *valve = _valve;
}

int cmd_valve_read_register(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "Reading valve %s register %s", argv[1], argv[2]);

  struct valve_t *valve;
  int err = cmd_valve_parse(sh, argv[1], &valve);
  if (err)
  {
    return 0;
  }

  uint8_t reg;
  err = parseInt(argv[2], &reg);
  if (err)
  {
    shell_error(sh, "Could not parse register: %s", argv[2]);
    return 0;
  }

  uint16_t data;
  err = valve_read_register(valve, reg, &data);
  if (err)
  {
    shell_error(sh, "Could not read valve: %d", err);
    return 0;
  }
  shell_print(sh, "Valve %02x register %02x: %04x", valve->id, reg, data);
  return 0;
}

int cmd_valve_write_register(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "Writng valve %s register %s value %s", argv[1], argv[2], argv[3]);

  struct valve_t *valve;
  int err = cmd_valve_parse(sh, argv[1], &valve);
  if (err)
  {
    return 0;
  }

  uint8_t reg;
  err = parseInt(argv[2], &reg);
  if (err)
  {
    shell_error(sh, "Could not parse register: %s", argv[2]);
    return 0;
  }

  uint16_t data;
  err = parseInt16(argv[3], &data);
  if (err)
  {
    shell_error(sh, "Could not parse data: %s", argv[3]);
    return 0;
  }

  err = valve_write_register(valve, reg, data);
  if (err)
  {
    shell_error(sh, "Could not read valve: %d", err);
    return 0;
  }
  return 0;
}

int cmd_valve_write_coil(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "Writng valve %s coil %s value %s", argv[1], argv[2], argv[3]);

  struct valve_t *valve;
  int err = cmd_valve_parse(sh, argv[1], &valve);
  if (err)
  {
    return 0;
  }

  uint8_t reg;
  err = parseInt(argv[2], &reg);
  if (err)
  {
    shell_error(sh, "Could not parse register: %s", argv[2]);
    return 0;
  }

  bool data;
  err = parseInt(argv[3], &data);
  if (err)
  {
    shell_error(sh, "Could not parse data: %s", argv[3]);
    return 0;
  }

  err = valve_write_coil(valve, reg, data);
  if (err)
  {
    shell_error(sh, "Could not read valve: %d", err);
    return 0;
  }
  shell_print(sh, "Valve %02x register %02x: %04x", valve->id, reg, data);
  return 0;
}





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

int cmd_rtc_read(const struct shell *sh, size_t argc, char **argv)
{

  struct rtc_time time;
  int err = rtc_get_date_time(&time);
  if (err)
  {
    shell_error(sh, "Failed to read real time clock: %d", err);
    return 0;
  }

  shell_print(sh, "Current time: %04d-%02d-%02dT%02d:%02d:%02dZ",
    time.tm_year + 1900,
    time.tm_mon + 1,
    time.tm_mday,
    time.tm_hour,
    time.tm_min,
    time.tm_sec
  );

  return 0;
}

int cmd_rtc_set(const struct shell *sh, size_t argc, char **argv)
{
  struct rtc_time time;

  int err = sscanf(argv[1], "%d-%d-%d-%dT%d:%d:%dZ",
    &time.tm_year,
    &time.tm_mon,
    &time.tm_mday,
    &time.tm_wday,
    &time.tm_hour,
    &time.tm_min,
    &time.tm_sec
  );

  if (err != 7)
  {
    shell_error(sh, "Could not parse input: %d", err);
    return 0;
  }

  time.tm_year -= 1900;
  time.tm_mon -= 1;
  time.tm_wday = time.tm_wday == 7 ? 0 : time.tm_wday;
  time.tm_nsec = 0;
  time.tm_yday = -1;
  time.tm_isdst = -1;

  shell_print(sh, "Current time: %04d-%02d-%02dT%02d:%02d:%02dZ",
    time.tm_year + 1900,
    time.tm_mon + 1,
    time.tm_mday,
    time.tm_hour,
    time.tm_min,
    time.tm_sec
  );

  err = rtc_set_date_time(&time);
  if (err)
  {
    shell_error(sh, "Failed to set real time clock: %d", err);
  }
  return 0;
}


SHELL_CMD_REGISTER(hello_world, NULL, "Print \"Hello World!\"", shell_hello_world);

SHELL_STATIC_SUBCMD_SET_CREATE(sub_cmd_valve,
  SHELL_CMD_ARG(list, NULL, "List all valves", cmd_valve_list, 1, 0),
  SHELL_CMD_ARG(discover, NULL, "Discover valves", cmd_valve_discover, 1, 0),
  SHELL_CMD_ARG(calibrate, NULL, "Calibrate valve position", cmd_valve_calibrate, 2, 0),
  SHELL_CMD_ARG(status, NULL, "Get valve status", cmd_valve_status, 2, 0),
  SHELL_CMD_ARG(clear_error, NULL, "Clear error status", cmd_valve_clear_error, 2, 0),
  SHELL_CMD_ARG(read, NULL, "Read valve position", cmd_valve_read, 2, 0),
  SHELL_CMD_ARG(write, NULL, "Write valve position", cmd_valve_write, 3, 0),
  SHELL_CMD_ARG(read_reg, NULL, "Read valve register", cmd_valve_read_register, 3, 0),
  SHELL_CMD_ARG(write_coil, NULL, "Write valve coil", cmd_valve_write_coil, 4, 0),
  SHELL_CMD_ARG(write_reg, NULL, "Write valve register", cmd_valve_write_register, 4, 0),
  SHELL_SUBCMD_SET_END
);

SHELL_STATIC_SUBCMD_SET_CREATE(sub_cmd_sprobe,
  SHELL_CMD_ARG(list, NULL, "List all soil_probes", cmd_soil_probe_list, 1, 0),
  SHELL_CMD_ARG(discover, NULL, "Discover soil probes", cmd_soil_probe_discover, 1, 0),
  SHELL_CMD_ARG(read, NULL, "Read soil probe measurement", cmd_soil_probe_read, 2, 0),
  SHELL_CMD_ARG(start, NULL, "Start soil probe measurement", cmd_soil_probe_start, 2, 0),
  SHELL_SUBCMD_SET_END
);

SHELL_STATIC_SUBCMD_SET_CREATE(sub_cmd_rtc,
  SHELL_CMD_ARG(read, NULL, "Get current time", cmd_rtc_read, 1, 0),
  SHELL_CMD_ARG(set, NULL, "Set current time. Format yyyy-MM-dd-DDThh:mm:ssZ", cmd_rtc_set, 2, 0),
  SHELL_SUBCMD_SET_END
);

SHELL_STATIC_SUBCMD_SET_CREATE(sub_cmd_flowerbed,
  SHELL_CMD_ARG(list, NULL, "List all flowerbeds", cmd_rtc_read, 1, 0),
  SHELL_CMD_ARG(show, NULL, "Show flowerbed", cmd_rtc_set, 2, 0),
  SHELL_CMD_ARG(create, NULL, "Create flowerbed", cmd_rtc_set, 1, 0),
  SHELL_CMD_ARG(remove, NULL, "Remove flowerbed", cmd_rtc_set, 2, 0),
  SHELL_CMD_ARG(measure, NULL, "Measure soil humidity of flowerbed", cmd_rtc_set, 2, 0),
  SHELL_CMD_ARG(setup, NULL, "Setup valves for flowerbed", cmd_rtc_set, 2, 0),
  SHELL_CMD_ARG(add_probe, NULL, "Add soil probe for flowerbed", cmd_rtc_set, 3, 0),
  SHELL_CMD_ARG(set_strategy, NULL, "Set soil humidity strategy for flowerbed", cmd_rtc_set, 3, 0),
  SHELL_CMD_ARG(add_valve, NULL, "Add add valve to flowerbed", cmd_rtc_set, 4, 0),
  SHELL_CMD_ARG(schedule, NULL, "Schedule flowerbed for watering", cmd_rtc_set, 4, 0),
  SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(valve, &sub_cmd_valve, "Valve control", NULL);
SHELL_CMD_REGISTER(sprobe, &sub_cmd_sprobe, "Soil probe control", NULL);
SHELL_CMD_REGISTER(rtc, &sub_cmd_rtc, "Real Time Clock (RTC)", NULL);
SHELL_CMD_REGISTER(flowerbed, &sub_cmd_flowerbed, "Flowerbed configuration", NULL);
