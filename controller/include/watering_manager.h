#include <zephyr/drivers/rtc.h>
#include "common.h"
#include "pump.h"
#include "flowerbed.h"
#include "rtc_timer.h"

#ifndef __IGC_WATERING_MANAGER_H__
#define __IGC_WATERING_MANAGER_H__

enum irrigation_work_type_t
{
  IRRIGATE,
  MEASURE
};

int watering_manager_schedule(uint8_t fb_id, struct rtc_time *tm, uint16_t tm_mask, enum irrigation_work_type_t wt, bool periodic);

#endif // __IGC_WATERING_MANAGER_H__