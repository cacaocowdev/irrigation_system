#include <zephyr/shell/shell.h>
#include <zephyr/sys/util.h>
#include <zephyr/device.h>
#include "igc_shell_common.h"

static struct device *board = DEVICE_DT_GET_ONE(power_board);

int cmd_battery_board_measure(const struct shell *sh, size_t argc, char **argv)
{
  uint8_t port;
  int err = parseInt(argv[1], &port);
  ASSERT_SHELL_ERROR("Could not read port: %s", argv[1]);
  
  

  return 0;
}

int cmd_battery_board_ps(const struct shell *sh, size_t argc, char **argv)
{

  return 0;
}

int cmd_battery_board_status(const struct shell *sh, size_t argc, char **argv)
{  

  return 0;
}

int cmd_battery_board_balancer_config(const struct shell *sh, size_t argc, char **argv)
{  

  return 0;
}

int cmd_battery_board_balancer_enable(const struct shell *sh, size_t argc, char **argv)
{  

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