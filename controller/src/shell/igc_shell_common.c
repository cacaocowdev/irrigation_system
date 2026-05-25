#include <zephyr/kernel.h>
#include "igc_shell_common.h"
#include <stdlib.h>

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

uint16_t getRtcTimeMask(struct rtc_time *time)
{
  uint16_t mask = 0;
  if (time->tm_mday != 99)
  {
    mask |= RTC_ALARM_TIME_MASK_MONTHDAY;
  }

  if (time->tm_wday != 99)
  {
    mask |= RTC_ALARM_TIME_MASK_WEEKDAY;
  }

  if (time->tm_hour != 99)
  {
    mask |= RTC_ALARM_TIME_MASK_HOUR;
  }

  if (time->tm_min != 99)
  {
    mask |= RTC_ALARM_TIME_MASK_MINUTE;
  }

  if (time->tm_sec != 99)
  {
    mask |= RTC_ALARM_TIME_MASK_SECOND;
  }

  return mask;
}