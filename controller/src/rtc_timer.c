#include <zephyr/drivers/rtc.h>
#include <zephyr/logging/log.h>
#include <string.h>
#include "rtc_timer.h"
#include "igc_rtc.h"

LOG_MODULE_REGISTER(rtc_timer, CONFIG_RTC_TIMER_LOG_LEVEL);

#define SECONDS_IN_MINUTE 60l
#define SECONDS_IN_HOUR (SECONDS_IN_MINUTE * 60)
#define SECONDS_IN_DAY (SECONDS_IN_HOUR * 24)
#define SECONDS_IN_WEEK (SECONDS_IN_DAY * 7)
#define DAYS_IN_YEAR 365
#define DAYS_IN_LEAP_YEAR (DAYS_IN_YEAR + 1)
#define DAYS_IN_4_YEARS (3 * DAYS_IN_YEAR + DAYS_IN_LEAP_YEAR)
#define DAYS_IN_100_YEARS (25 * DAYS_IN_4_YEARS - 1)
#define DAYS_IN_400_YEARS (4 * DAYS_IN_100_YEARS + 1)
#define DAYS_TO_1970 (5 * DAYS_IN_400_YEARS - 7 * DAYS_IN_4_YEARS - 2 * DAYS_IN_YEAR - 1)

#ifndef CONFIG_RTC

#define RTC_ALARM_TIME_MASK_SECOND      1 
#define RTC_ALARM_TIME_MASK_MINUTE      2
#define RTC_ALARM_TIME_MASK_HOUR        4
#define RTC_ALARM_TIME_MASK_MONTHDAY    8
#define RTC_ALARM_TIME_MASK_MONTH       16
#define RTC_ALARM_TIME_MASK_YEAR        32
#define RTC_ALARM_TIME_MASK_WEEKDAY     64
#define RTC_ALARM_TIME_MASK_YEARDAY     128 
#define RTC_ALARM_TIME_MASK_NSEC        256


#define rtc_time tm

#include <time.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>


void rtc_get_date_time(struct rtc_time *rt)
{
    time_t t;
    time(&t);
    gmtime_r(&t, (struct tm*) rt);
}

#endif

#define RTC_ALARM_FULL_SUPPORTED_MASK (RTC_ALARM_TIME_MASK_SECOND | RTC_ALARM_TIME_MASK_MINUTE | \
                           RTC_ALARM_TIME_MASK_HOUR   | RTC_ALARM_TIME_MASK_MONTHDAY )
#define RTC_ALARM_ISO8601 (RTC_ALARM_TIME_MASK_SECOND | RTC_ALARM_TIME_MASK_MINUTE | \
                           RTC_ALARM_TIME_MASK_HOUR   | RTC_ALARM_TIME_MASK_MONTHDAY | \
                           RTC_ALARM_TIME_MASK_MONTH  | RTC_ALARM_TIME_MASK_YEAR )

static sys_dlist_t rtc_timer_list = SYS_DLIST_STATIC_INIT(&rtc_timer_list);

static struct k_spinlock rtc_timer_lock;

static struct rtc_timer_t *first(void)
{
    sys_dnode_t *t = sys_dlist_peek_head(&rtc_timer_list);

	return (t == NULL) ? NULL : CONTAINER_OF(t, struct rtc_timer_t, node);
}

static struct rtc_timer_t *next(struct rtc_timer_t *t)
{
	sys_dnode_t *n = sys_dlist_peek_next(&rtc_timer_list, &t->node);

	return (n == NULL) ? NULL : CONTAINER_OF(n, struct rtc_timer_t, node);
}

static void remove_rtc_timer(struct rtc_timer_t *t)
{
	sys_dlist_remove(&t->node);
}

static void rtc_timer_arm();

static void rtc_timer_expiry(const struct device *dev, uint16_t id, void *user_data)
{
    struct rtc_timer_t *t = (struct rtc_timer_t *) user_data;
    time_t curr = t->_next;
    do
    {
        remove_rtc_timer(t);
    
        if (t->period_mask != 0)
        {
            // TODO calc next period
            rtc_timer_start_periodic(t, t->period_mask, &t->period);
        }

        t->callback(t);

        t = first();
    } while (t != NULL && t->_next <= curr + 2);
    rtc_timer_arm();
}

static void rtc_timer_arm()
{
    struct rtc_timer_t *timer = first();
    if (timer == NULL) return;
    struct tm t;
    gmtime_r(&timer->_next, &t);
    igc_rtc_alarm_set_callback(0, rtc_timer_expiry, timer);
    igc_rtc_alarm_set_time(0, RTC_ALARM_FULL_SUPPORTED_MASK, (struct rtc_time *) &t);
}

bool is_leap_year(uint16_t year)
{
    return (year % 400 == 0) || ((year % 100 != 0) && (year % 4 == 0));
}

uint16_t days_in_year_from_month(uint16_t year, uint8_t month)
{
    uint16_t days = 0;
    switch (month)
    {
        case 11: days += 30;
        case 10: days += 31;
        case 9: days += 30;
        case 8: days += 31;
        case 7: days += 31;
        case 6: days += 30;
        case 5: days += 31;
        case 4: days += 30;
        case 3: days += 31;
        case 2: days += 28; if (is_leap_year(year)) days += 1;
        case 1: days += 31;
        default: break;
    }

    return days;
}

int tm_to_time(const struct rtc_time *t, uint16_t mask, time_t *result)
{
    time_t r = 0;

    uint32_t seconds = 0;
    if (mask == 0 || (mask & RTC_ALARM_TIME_MASK_SECOND))
    {
        seconds += t->tm_sec;
    }

    if (mask == 0 || (mask & RTC_ALARM_TIME_MASK_MINUTE))
    {
        seconds += t->tm_min * SECONDS_IN_MINUTE;
    }

    if (mask == 0 || (mask & RTC_ALARM_TIME_MASK_HOUR))
    {
        seconds += t->tm_hour * SECONDS_IN_HOUR;
    }

    if (mask == 0 || (mask & RTC_ALARM_TIME_MASK_MONTHDAY))
    {
        seconds += (t->tm_mday-1) * SECONDS_IN_DAY;
    }

    if (mask == 0 || (mask & RTC_ALARM_TIME_MASK_MONTH))
    {
        seconds += days_in_year_from_month(t->tm_year, t->tm_mon) * SECONDS_IN_DAY;
    }

    r = seconds;

    if (mask == 0 || (mask & RTC_ALARM_TIME_MASK_YEAR))
    {
        uint32_t year = t->tm_year + 1900;
        uint32_t days = 0;
        days += (year / 400) * DAYS_IN_400_YEARS;
        year %= 400;
        days += (year / 100) * DAYS_IN_100_YEARS;
        year %= 100;
        days += (year / 4) * DAYS_IN_4_YEARS;
        year %= 4;
        days += year * DAYS_IN_YEAR;
        days -= DAYS_TO_1970;
        r += days * SECONDS_IN_DAY;
    }

    *result = r;

    return 0;
}

int time_add(struct rtc_time *base, uint16_t mask_base, struct rtc_time *add, uint16_t mask_add)
{
    time_t base_time, add_time;
    if (mask_add & (RTC_ALARM_TIME_MASK_NSEC | RTC_ALARM_TIME_MASK_YEAR | RTC_ALARM_TIME_MASK_YEARDAY | RTC_ALARM_TIME_MASK_MONTH | RTC_ALARM_TIME_MASK_WEEKDAY))
    {
        return -1;
    }
    tm_to_time(base, mask_base, &base_time);
    tm_to_time(add, mask_add, &add_time);
    time_t result_time = base_time + add_time;
    gmtime_r(&result_time, rtc_time_to_tm(base));

    return 0;
}

int rtc_timer_schedule(struct rtc_timer_t *timer)
{
    struct rtc_time rt;
    rtc_get_date_time(&rt);
    time_t curr;
    tm_to_time(&rt, RTC_ALARM_ISO8601, &curr);

    if (curr > timer->_next)
    {
        return -1;
    }

    // TODO check if timer is already enqueued

    K_SPINLOCK(&rtc_timer_lock) {
        struct rtc_timer_t *t;

        for (t = first(); t != NULL; t = next(t))
        {
            if (t->_next > timer->_next)
            {
                sys_dlist_insert(&t->node, &timer->node);
                break;
            }
        }

        if (t == NULL)
        {
            sys_dlist_append(&rtc_timer_list, &timer->node);
        }

        if (timer == first())
        {
            rtc_timer_arm();
        }
    }
    return 0;
}

int rtc_timer_start_fixed(struct rtc_timer_t *timer, uint16_t mask, struct rtc_time *timeptr)
{

    struct rtc_time rt;
    int err = 0;
    if (mask != RTC_ALARM_ISO8601)
    {
        LOG_INF("Relative time");
        rtc_get_date_time(&rt);
        err = time_add(&rt, RTC_ALARM_ISO8601, timeptr, mask);
    }
    else
    {
        memcpy(&rt, timeptr, sizeof(rt));
    }
    
    if (err)
    {
        return err;
    }

    tm_to_time(&rt, RTC_ALARM_ISO8601, &timer->_next);
    

    LOG_INF("Alarm time: %04d-%02d-%02dT%02d:%02d:%02dZ",
    rt.tm_year + 1900,
    rt.tm_mon + 1,
    rt.tm_mday,
    rt.tm_hour,
    rt.tm_min,
    rt.tm_sec
  );
    timer->period_mask = 0;

    LOG_INF("Schedule timer for %lld, mask = %d", timer->_next, mask);
    
    return rtc_timer_schedule(timer);
}

int rtc_timer_start_periodic(struct rtc_timer_t *timer, uint16_t mask, struct rtc_time *period)
{

    struct rtc_time rt;
    rtc_get_date_time(&rt);

    time_t curr;
    tm_to_time(&rt, RTC_ALARM_ISO8601, &curr);

    bool is_ms = true;

#define APPLY_IF_MASKED(m, v) \
    if (mask & m) {          \
      rt.v = period->v;     \
      is_ms = false;          \
    } else if (!is_ms) {      \
        rt.v = 0;            \
    }

    if (mask & RTC_ALARM_TIME_MASK_WEEKDAY)
    {
        time_t t = curr + ((((period->tm_wday + 7) ) % 7 - rt.tm_wday) * SECONDS_IN_DAY);
        gmtime_r(&t, (struct tm *) &rt);
    }

    APPLY_IF_MASKED(RTC_ALARM_TIME_MASK_MONTHDAY, tm_mday);
    APPLY_IF_MASKED(RTC_ALARM_TIME_MASK_WEEKDAY, tm_wday);
    APPLY_IF_MASKED(RTC_ALARM_TIME_MASK_HOUR, tm_hour);
    APPLY_IF_MASKED(RTC_ALARM_TIME_MASK_MINUTE, tm_min);
    APPLY_IF_MASKED(RTC_ALARM_TIME_MASK_SECOND, tm_sec);

    time_t next;
    tm_to_time(&rt, RTC_ALARM_ISO8601, &next);

    if (next < (curr + 2))
    {
        time_t diff = curr - next + 2;
        if (mask & RTC_ALARM_TIME_MASK_MONTHDAY)
        {
            rt.tm_mon = (rt.tm_mon + 1) % 11;
            if (rt.tm_mon == 0)
            {
                rt.tm_year += 1;
            }
        }
        else if (mask & RTC_ALARM_TIME_MASK_WEEKDAY)
        {
            rt.tm_mday += ((diff + SECONDS_IN_WEEK - 1) / SECONDS_IN_WEEK) * 7;
        } else if (mask & RTC_ALARM_TIME_MASK_HOUR)
        {
            rt.tm_mday += (diff + SECONDS_IN_DAY - 1) / SECONDS_IN_DAY;
        } else if (mask & RTC_ALARM_TIME_MASK_MINUTE)
        {
            rt.tm_hour += (diff + SECONDS_IN_HOUR - 1) / SECONDS_IN_HOUR;
        } else if (mask & RTC_ALARM_TIME_MASK_SECOND)
        {
            rt.tm_min += (diff + SECONDS_IN_MINUTE - 1) / SECONDS_IN_MINUTE;
        }
        tm_to_time(&rt, RTC_ALARM_ISO8601, &next);
    }

    timer->_next = next;

    timer->period_mask = mask;
    memcpy(&timer->period, period, sizeof(struct tm));

    LOG_INF("Schedule timer for %lld", timer->_next);
    

    return rtc_timer_schedule(timer);
}

#ifndef CONFIG_RTC

void print_tm(struct tm *t)
{
    printf("%04d-%02d-%02dT%02d:%02d:%02dZ",
    t->tm_year + 1900,
    t->tm_mon + 1,
    t->tm_mday,
    t->tm_hour,
    t->tm_min,
    t->tm_sec
  );
}

int main()
{

    printf("Testing:\n\r");

    struct tm t = {
      .tm_year = 500,
      .tm_mon = 1,
      .tm_mday = 28,
      .tm_hour = 16,
      .tm_min = 10,
      .tm_sec = 5
    };

    struct tm add = {
        .tm_mday = 1,
        .tm_hour = 17
        .tm_sec = 30
    };

    struct tm e = {
      .tm_year = 100,
      .tm_mon = 1,
      .tm_mday = 29,
      .tm_hour = 16,
      .tm_min = 10,
      .tm_sec = 5
    };

    printf("Expected:\t");
    print_tm(&e);
    time_add(&t, RTC_ALARM_ISO8601, &add, RTC_ALARM_TIME_MASK_MONTHDAY);

    printf("\r\nActual:\t\t");
    print_tm(&t);

    printf("\r\n");


    return 0;
}

#endif