#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/rtc.h>
#include <zephyr/sys/util.h>

#include "igc_rtc.h"

const struct device *const rtc = DEVICE_DT_GET(DT_ALIAS(rtc));

int rtc_set_date_time(const struct rtc_time *tm)
{
  return rtc_set_time(rtc, tm);
}

int rtc_get_date_time(struct rtc_time *tm)
{
  return rtc_get_time(rtc, tm);
}

int rtc_alarm_get_date_time(uint16_t id, uint16_t *mask, struct rtc_time *timeptr)
{
  return rtc_alarm_get_time(rtc, id, mask, timeptr);
}

int igc_rtc_alarm_set_callback(uint16_t id, rtc_alarm_callback callback, void *user_data)
{
  return rtc_alarm_set_callback(rtc, id, callback, user_data);
}

int igc_rtc_alarm_set_time(uint16_t id, uint16_t mask, const struct rtc_time *timeptr)
{
  return rtc_alarm_set_time(rtc, id, mask, timeptr);
}

int igc_rtc_alarm_is_pending(uint16_t id)
{
  return rtc_alarm_is_pending(rtc, id);
}