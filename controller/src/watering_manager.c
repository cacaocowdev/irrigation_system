#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include "watering_manager.h"
extern struct k_heap igc_heap;

struct k_work_q irrigation_queue;
struct k_work_queue_config irrigation_queue_cfg = {
  .name = "irrig_q",
  .no_yield = false,
  .essential = true,
  .work_timeout_ms = 0
};

K_THREAD_STACK_DEFINE(irrigation_queue_stack, CONFIG_IGC_IRRIGATION_QUEUE_STACK_SIZE);

LOG_MODULE_REGISTER(igc_watering_manager, CONFIG_IGC_FLOWERBED_LOG_LEVEL);

struct irrigation_work_t 
{
  uint8_t flowerbed_id;
  enum irrigation_work_type_t wt;
  struct k_work work;
  struct rtc_timer_t timer;
};

int watering_manager_done(struct irrigation_work_t *task);
void watering_manager_error(struct irrigation_work_t *task);

static void watering_manager_work_item(struct k_work *w)
{
  struct irrigation_work_t *task = CONTAINER_OF(w, struct irrigation_work_t, work);

  struct flowerbed_t *f;
  int err = flowerbed_load(task->flowerbed_id, &f, false);
  if (err)
  {
    watering_manager_error(task);
    return;
  }

  switch (task->wt)
  {
    case IRRIGATE:   
      err = flowerbed_prepare_valves(f);
      if (err)
      {
        watering_manager_error(task);
        return;
      }
      struct pump_t *p;
      err = pump_load(f->pump_id, &p, false);
      if (err)
      {
        watering_manager_error(task);
        return;
      }
      err = pump_start(p, K_SECONDS(f->pump_duration));
      if (err)
      {
        watering_manager_error(task);
        return;
      }
      err = pump_wait(p, K_SECONDS(f->pump_duration + 1));
      if (err)
      {
        LOG_ERR("Pump never stopped");
      }
      break;
    case MEASURE:
      uint16_t measurement;
      err = flowerbed_read_soil_humidity(f, &measurement);
      if (err)
      {
        watering_manager_error(task);
        return;
      }
      if (measurement < f->threshold)
      {
        watering_manager_schedule(f->id, NULL, 0, IRRIGATE, false);
      }
      break;
  }

  if (!task->timer.period_mask)
  {
    watering_manager_done(task);
  }
}

static void watering_manager_rtc_callback(struct rtc_timer_t *timer)
{
  struct irrigation_work_t *w = (struct irrigation_work_t *) timer->userdata;
  k_work_submit_to_queue(&irrigation_queue, &w->work);
}

int watering_manager_schedule(uint8_t fb_id, struct rtc_time *tm, uint16_t tm_mask, enum irrigation_work_type_t wt, bool periodic)
{
  int err = 0;
  struct irrigation_work_t *w = k_heap_alloc(&igc_heap, sizeof(struct irrigation_work_t), K_NO_WAIT);
  if (w == NULL)
  {
    return -1;
  }

  w->flowerbed_id = fb_id;
  struct rtc_timer_t *timer = &w->timer;
  timer->callback = watering_manager_rtc_callback;
  timer->userdata = w;
  k_work_init(&w->work, watering_manager_work_item);

  if (tm == NULL)
  { 
    w->timer.period_mask = 0;
    k_work_submit_to_queue(&irrigation_queue, &w->work);
  }
  else if (periodic)
  {
    err = rtc_timer_start_periodic(timer, tm_mask, tm);
  }
  else
  {
    err = rtc_timer_start_fixed(timer, tm_mask, tm);
  }
  if (err)
  {
    k_heap_free(&igc_heap, w);
    return -1;
  }

  return 0;
}

void watering_manager_error(struct irrigation_work_t *task)
{
  if (task->timer.period_mask == 0)
  {
    watering_manager_done(task);
  }
}

int watering_manager_done(struct irrigation_work_t *task)
{
  k_heap_free(&igc_heap, task);
  return 0;
}

int watering_manager_save(void)
{
  return 0;
}

int watering_manager_load(void)
{
  return 0;
}

int watering_manager_init(void)
{
  k_work_queue_init(&irrigation_queue);
  k_work_queue_start(&irrigation_queue, irrigation_queue_stack, CONFIG_IGC_IRRIGATION_QUEUE_STACK_SIZE, 0, &irrigation_queue_cfg);

  return 0;
}

SYS_INIT(watering_manager_init, POST_KERNEL, 32);