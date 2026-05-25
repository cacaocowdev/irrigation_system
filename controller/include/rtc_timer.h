#ifndef __IGC_RTC_TIMER_H__
#define __IGC_RTC_TIMER_H__

#include <zephyr/kernel.h>
#include <stdint.h>
#include <time.h>

struct rtc_timer_t; 

typedef void(* rtc_timer_expiry_t) (struct rtc_timer_t *timer);

struct rtc_timer_t
{
  sys_dnode_t node;
  struct rtc_time period;
  uint16_t period_mask;
  rtc_timer_expiry_t callback;
  void *userdata;
  time_t _next;
};

int rtc_timer_start_fixed(struct rtc_timer_t *timer, uint16_t mask, struct rtc_time *timeptr);
int rtc_timer_start_periodic(struct rtc_timer_t *timer, uint16_t mask, struct rtc_time *period);

#endif // __IGC_RTC_TIMER_H__