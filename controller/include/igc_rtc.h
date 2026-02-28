#include "common.h"
#include <zephyr/drivers/rtc.h>

#ifndef __IGC_RTC_H__
#define __IGC_RTC_H__

int rtc_set_date_time(const struct rtc_time *tm);
int rtc_get_date_time(struct rtc_time *tm);

#endif // __IGC_RTC_H__