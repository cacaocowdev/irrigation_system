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
