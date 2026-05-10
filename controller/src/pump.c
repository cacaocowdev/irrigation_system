#include "pump.h"
#include "power_output.h"
extern struct k_heap igc_heap;

void pump_timer_expired(struct k_timer *timer) {
  struct pump_t *pump = k_timer_user_data_get(timer);
  pump_stop(pump);
}

void pump_timer_stopped(struct k_timer *timer) {
  struct pump_t *pump = k_timer_user_data_get(timer);
}

int pump_create(struct pump_t **ret_pump, uint8_t power_output_id)
{
  if (ret_pump == NULL)
  {
    return -3;
  }
  
  int err;

  if (power_output_id >= power_output_get_num())
  {
    return -2;
  }
  
  struct pump_t *pump = k_heap_alloc(&igc_heap, sizeof(struct pump_t), K_NO_WAIT);
  if (pump == NULL)
  {
    return -1;
  }

  pump->power_output = power_output_id;

  k_timer_init(&pump->timer, pump_timer_expired, pump_timer_stopped);

  k_timer_user_data_set(&pump->timer, pump);

  err = k_sem_init(&pump->sem, 1, 1);
  if (err)
  {
    goto cleanup;
  }
  
  *ret_pump = pump;

  return 0;
cleanup:
  k_heap_free(&igc_heap, pump);
  return err;
}

int pump_remove(struct pump_t *pump)
{
  int err;

  if (pump == NULL)
  {
    return 0;
  }
  err = pump_stop(pump);
  if (err)
  {
    return -1;
  }

  k_heap_free(&igc_heap, pump);

  return 0;
}

int pump_start(struct pump_t *pump, k_timeout_t duration)
{
  if (pump == NULL)
  {
    return -3;
  }

  int err;
  if (k_sem_take(&pump->sem, K_NO_WAIT))
  {
    return -1;
  }

  const struct device *dev;
  err = power_output_get_by_idx(pump->power_output, &dev);
  if (err)
  {
    return -2;
  }
  power_output_set(dev, 1);

  k_timer_start(&pump->timer, duration, K_NO_WAIT);

  return 0;
}

int pump_stop(struct pump_t *pump)
{
  if (pump == NULL)
  {
    return -3;
  }
  
  const struct device *dev;
  int err = power_output_get_by_idx(pump->power_output, &dev);
  if (err)
  {
    return -2;
  }
  power_output_set(dev, 0);

  k_timer_stop(&pump->timer);

  k_sem_give(&pump->sem);

  return 0;
}

int pump_status(struct pump_t *pump, uint8_t *status)
{
  if (pump == NULL)
  {
    return -3;
  }
  
  *status = !k_sem_count_get(&pump->sem);
  return 0;
}