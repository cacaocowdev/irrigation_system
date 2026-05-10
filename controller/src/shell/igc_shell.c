#include <zephyr/shell/shell.h>
#include <zephyr/sys/util.h>
#include <zephyr/drivers/rtc.h>
#include <stdlib.h>
#include "valve.h"
#include "soil_probe.h"
#include "igc_rtc.h"
#include "rtc_timer.h"

#include "igc_shell_common.h"

extern struct k_heap igc_heap;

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

void igc_rtc_alarm_callback(const struct device *dev, uint16_t id, void *user_data)
{
  printk("ALARM!");
}

#define RTC_ALARM_SUPPORTED_FIELDS \
  (RTC_ALARM_TIME_MASK_SECOND | RTC_ALARM_TIME_MASK_MINUTE	\
	| RTC_ALARM_TIME_MASK_HOUR | RTC_ALARM_TIME_MASK_MONTHDAY)

int cmd_rtc_alarm(const struct shell *sh, size_t argc, char **argv)
{
  struct rtc_time time;

  int err = sscanf(argv[1], "%dT%d:%d:%dZ",
    &time.tm_mday,
    &time.tm_hour,
    &time.tm_min,
    &time.tm_sec
  );

  if (err != 4)
  {
    shell_error(sh, "Could not parse input: %d", err);
    return 0;
  }

  time.tm_mon -= 1;
  time.tm_nsec = 0;
  time.tm_yday = -1;
  time.tm_isdst = -1;

  shell_print(sh, "Alarm time: %02dT%02d:%02d:%02dZ",
    time.tm_mday,
    time.tm_hour,
    time.tm_min,
    time.tm_sec
  );

  igc_rtc_alarm_set_callback(0, igc_rtc_alarm_callback, NULL);
  err = igc_rtc_alarm_set_time(0, RTC_ALARM_SUPPORTED_FIELDS, &time);
  if (err)
  {
    shell_error(sh, "Failed to set alarm: %d", err);
  }
  return 0;
}

static void timer_schedule_cb(struct rtc_timer_t *timer)
{
  printk("ALARM");
  printk((char *)&timer[1]);

  if (timer->period_mask == 0)
  {
    k_heap_free(&igc_heap, timer);
  }
}

/**
  Input
  Beispiel 1:
  9999-99-99-99T18:99:99
*/
int cmd_rtc_schedule_at(const struct shell *sh, size_t argc, char **argv)
{
  // Parse time
  struct rtc_time time;
  uint16_t mask = 0;
  bool relative = true;

  int err = sscanf(argv[1], "%d-%dT%d:%d:%dZ",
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

  if (time.tm_mday != 99)
  {
    mask |= RTC_ALARM_TIME_MASK_MONTHDAY;
  }

  if (time.tm_wday != 99)
  {
    mask |= RTC_ALARM_TIME_MASK_WEEKDAY;
  }

  if (time.tm_hour != 99)
  {
    mask |= RTC_ALARM_TIME_MASK_HOUR;
  }

  if (time.tm_min != 99)
  {
    mask |= RTC_ALARM_TIME_MASK_MINUTE;
  }

  if (time.tm_sec != 99)
  {
    mask |= RTC_ALARM_TIME_MASK_SECOND;
  }

  time.tm_year = 0;
  time.tm_mon = 0;
  time.tm_wday = time.tm_wday == 7 ? 0 : time.tm_wday;
  time.tm_nsec = 0;
  time.tm_yday = -1;
  time.tm_isdst = -1;

  // Parse message
  uint8_t *msg = argv[2];

  struct rtc_timer_t *t = (struct rtc_timer_t *) k_heap_alloc(&igc_heap, sizeof(struct rtc_timer_t) + strlen(msg), K_NO_WAIT);
  if (!t)
  {
    shell_error(sh, "Failed to allocate memory for rtc_timer_t");
    return 0;
  }

  memcpy(&t[1], msg, strlen(msg));

  t->callback = timer_schedule_cb;
  t->userdata = msg;

  
  shell_print(sh, "Alarm time: %04d-%02d-%02dT%02d:%02d:%02dZ",
    time.tm_year + 1900,
    time.tm_mon + 1,
    time.tm_mday,
    time.tm_hour,
    time.tm_min,
    time.tm_sec
  );

  err = rtc_timer_start_fixed(t, mask, &time);
  if (err)
  {
    shell_error(sh, "Failed to start timer, err = %d", err);
    k_heap_free(&igc_heap, t);
    return 0;
  }

  return 0;
}

/**
  Input
  Beispiel 1:
  9999-99-99-99T18:99:99
*/
int cmd_rtc_schedule_periodic(const struct shell *sh, size_t argc, char **argv)
{
  // Parse time
  struct rtc_time time;
  uint16_t mask = 0;

  int err = sscanf(argv[1], "%d-%dT%d:%d:%dZ",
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

  if (time.tm_mday != 99)
  {
    mask |= RTC_ALARM_TIME_MASK_MONTHDAY;
  }

  if (time.tm_wday != 99)
  {
    mask |= RTC_ALARM_TIME_MASK_WEEKDAY;
  }

  if (time.tm_hour != 99)
  {
    mask |= RTC_ALARM_TIME_MASK_HOUR;
  }

  if (time.tm_min != 99)
  {
    mask |= RTC_ALARM_TIME_MASK_MINUTE;
  }

  if (time.tm_sec != 99)
  {
    mask |= RTC_ALARM_TIME_MASK_SECOND;
  }

  time.tm_year -= 1900;
  time.tm_mon -= 1;
  time.tm_wday = time.tm_wday == 7 ? 0 : time.tm_wday;
  time.tm_nsec = 0;
  time.tm_yday = -1;
  time.tm_isdst = -1;

  // Parse message
  uint8_t *msg = argv[2];

  struct rtc_timer_t *t = (struct rtc_timer_t *) k_heap_alloc(&igc_heap, sizeof(struct rtc_timer_t) + strlen(msg), K_NO_WAIT);
  if (!t)
  {
    shell_error(sh, "Failed to allocate memory for rtc_timer_t");
    return 0;
  }

  memcpy(&t[1], msg, strlen(msg));

  t->callback = timer_schedule_cb;
  t->userdata = msg;

  err = rtc_timer_start_periodic(t, mask, &time);
  if (err)
  {
    shell_error(sh, "Failed to start timer, err = %d", err);
    k_heap_free(&igc_heap, t);
    return 0;
  }

  return 0;
}

SHELL_CMD_REGISTER(hello_world, NULL, "Print \"Hello World!\"", shell_hello_world);

SHELL_STATIC_SUBCMD_SET_CREATE(sub_cmd_rtc,
  SHELL_CMD_ARG(read, NULL, "Get current time", cmd_rtc_read, 1, 0),
  SHELL_CMD_ARG(set, NULL, "Set current time. Format yyyy-MM-dd-DDThh:mm:ssZ", cmd_rtc_set, 2, 0),
  SHELL_CMD_ARG(schedule_at, NULL, "Set alarm at. Format yyyy-MM-dd-DDThh:mm:ssZ", cmd_rtc_schedule_at, 3, 0),
  SHELL_CMD_ARG(schedule_periodic, NULL, "Set alarm repeating. Format dd-DDThh:mm:ssZ", cmd_rtc_schedule_periodic, 3, 0),
  SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(rtc, &sub_cmd_rtc, "Real Time Clock (RTC)", NULL);
