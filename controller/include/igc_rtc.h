#include <zephyr/drivers/rtc.h>

int rtc_set_date_time(const struct rtc_time *tm);
int rtc_get_date_time(struct rtc_time *tm);