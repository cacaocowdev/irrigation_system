#include <zephyr/shell/shell.h>
#include <zephyr/sys/util.h>
#include <stdlib.h>
#include "valve.h"
#include "igc_shell_common.h"

int cmd_valve_list(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "List of valves");
  int err;
  struct valve_t *valves[5];
  size_t len;
  size_t offset = 0;
  do {
    len = 5;
    err = valve_list(valves, &len, offset);
    if (err)
    {
      shell_error(sh, "Failed to iterate over valves: %d", err);
      return 0;
    }
    offset += len;

    for (int i = 0; i < len; i++)
    {
      shell_print(sh, "ID = 0x%02x, positions = %d", valves[i]->id, valves[i]->positions);

    }
  } while (len);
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
    err = valve_list(&valves[0], &len, offset);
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

  struct valve_t *valve = valve_get_by_id(addr);
  if (!valve)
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

  struct valve_t *valve = valve_get_by_id(addr);
  if (!valve)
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

  struct valve_t *valve = valve_get_by_id(addr);
  if (!valve)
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

  struct valve_t *_valve = valve_get_by_id(addr);
  if (!_valve)
  {
    shell_error(sh, "Could not find valve with address: 0x%2x", addr);
    return -1;
  }

  *valve = _valve;
  return 0;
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

  uint8_t data;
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

SHELL_CMD_REGISTER(valve, &sub_cmd_valve, "Valve control", NULL);