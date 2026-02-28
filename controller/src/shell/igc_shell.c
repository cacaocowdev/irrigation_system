#include <zephyr/shell/shell.h>
#include <zephyr/sys/util.h>
#include <zephyr/drivers/rtc.h>
#include <stdlib.h>
#include "valve.h"
#include "soil_probe.h"
#include "igc_rtc.h"

#include "igc_shell_common.h"

int shell_hello_world(const struct shell *sh, size_t argc, char **argv)
{
  shell_print(sh, "Hello World!");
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

SHELL_STATIC_SUBCMD_SET_CREATE(sub_cmd_rtc,
  SHELL_CMD_ARG(read, NULL, "Get current time", cmd_rtc_read, 1, 0),
  SHELL_CMD_ARG(set, NULL, "Set current time. Format yyyy-MM-dd-DDThh:mm:ssZ", cmd_rtc_set, 2, 0),
  SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(rtc, &sub_cmd_rtc, "Real Time Clock (RTC)", NULL);
