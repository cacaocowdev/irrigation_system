#include "common.h"
#include <zephyr/drivers/rtc.h>

#ifndef __IGC_RTC_H__
#define __IGC_RTC_H__

int rtc_set_date_time(const struct rtc_time *tm);
int rtc_get_date_time(struct rtc_time *tm);
int rtc_alarm_get_date_time(uint16_t id, uint16_t *mask, struct rtc_time *timeptr);
int igc_rtc_alarm_set_callback(uint16_t id, rtc_alarm_callback callback, void *user_data);
int igc_rtc_alarm_set_time(uint16_t id, uint16_t mask, const struct rtc_time *timeptr);
int igc_rtc_alarm_is_pending(uint16_t id);

#endif // __IGC_RTC_H__