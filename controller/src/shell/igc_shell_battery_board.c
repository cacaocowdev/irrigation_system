#include <zephyr/shell/shell.h>
#include <zephyr/sys/util.h>
#include <zephyr/device.h>
#include <stdbool.h>
#include "igc_shell_common.h"
#include "power_board.h"

static const struct device *board = DEVICE_DT_GET_ONE(power_board);

int cmd_battery_board_measure(const struct shell *sh, size_t argc, char **argv)
{
  // battery board measure <port:0-3>
  uint8_t port;
  int err = parseInt(argv[1], &port);
  ASSERT_SHELL_ERROR("Could not read port: %s", argv[1]);
  
  err = power_board_select_battery(board, port);
  ASSERT_SHELL_ERROR("Could not select battery, err = %d", err);
  
  uint16_t measurement;
  err = power_board_read_adc(board, BATTERY_CELL, &measurement);
  ASSERT_SHELL_ERROR("Could not read adc, err = %d", err);

  shell_print(sh, "Battery level: %d", measurement);

  return 0;
}

int cmd_battery_board_ps(const struct shell *sh, size_t argc, char **argv)
{
  // battery_board ps <v12|v24> <0|1>

  // parse rail
  enum power_board_rail_t rail = V24_RAIL;
  if (strcmp(argv[1], "v12") == 0)
  {
    rail = V12_RAIL;
  }
  else if (strcmp(argv[1], "v24") != 0)
  {
    shell_error(sh, "Invalid parameter for rail: %s", argv[2]);
    return 0;
  }

  // parse enable/disable
  uint8_t enable_i;
  int err = parseInt(argv[2], &enable_i);
  ASSERT_SHELL_ERROR("Could not read state: %s", argv[2]);

  err = enable_i >= 2;
  ASSERT_SHELL_ERROR("Invalid state: : %d", enable_i);
  
  err = power_board_rail_enable(board, rail, enable_i);
  ASSERT_SHELL_ERROR("Could not change rail state, err = %d", err);

  return 0;
}

int cmd_battery_board_status(const struct shell *sh, size_t argc, char **argv)
{  
  struct power_board_status_t status;
  int err = power_board_status(board, &status);
  ASSERT_SHELL_ERROR("Could not read board status, err = %d", err);

  // Print board status
  shell_print(sh, "{"
    "\"rails\": {"
      "\"v12\": %d,"
      "\"v24\": %d"
    "},"
    "\"stats\": {"
      "\"1\": %d,"
      "\"2\": %d"
    "},"
    "\"charge_term\": %d,"
    "\"balancer\": {"
      "\"en\": %d,"
      "\"pwm\": %d"
    "},"
    "\"battery_selection\": {"
      "\"en\": %d,"
      "\"selected\": %d"
    "},"
  "}",
    status.rail_v12,
    status.rail_v24,
    status.stats0,
    status.stats1,
    status.ch_term_en,
    status.bat_bal_pwm,
    status.bat_bal_en,
    status.bat_sel_en,
    status.bat_sel);

  return 0;
}

int cmd_battery_board_balancer_config(const struct shell *sh, size_t argc, char **argv)
{  

  return 0;
}

int cmd_battery_board_balancer_enable(const struct shell *sh, size_t argc, char **argv)
{  

  // battery_board balancer_enable <0|1>

  // Parse true false
  uint8_t enable_i;
  int err = parseInt(argv[1], &enable_i);
  ASSERT_SHELL_ERROR("Could not read state: %s", argv[1]);

  err = enable_i >= 2;
  ASSERT_SHELL_ERROR("Invalid state: : %d", enable_i);
  
  // enable disable board
  err = power_board_balancer_enable(board, enable_i);
  ASSERT_SHELL_ERROR("Could not change balancer state, err = %d", err);

  return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(sub_cmd_battery_board,
  SHELL_CMD_ARG(measure, NULL, "Measure battery level\n\rbattery_board measure <port>", cmd_battery_board_measure, 2, 0),
  SHELL_CMD_ARG(ps, NULL, "Enable power supply\n\rbattery_board ps <rail> <on>", cmd_battery_board_ps, 3, 0),
  SHELL_CMD_ARG(status, NULL, "Read status pins", cmd_battery_board_status, 1, 0),
  SHELL_CMD_ARG(balancer_config, NULL, "Configure battery balanacer", cmd_battery_board_balancer_config, 3, 0),
  SHELL_CMD_ARG(balancer_enable, NULL, "Enable battery balancer", cmd_battery_board_balancer_enable, 2, 0),  
  SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(battery_board, &sub_cmd_battery_board, "Control battery board", NULL);