#include "pump.h"
#include "power_output.h"
#include <zephyr/logging/log.h>
#include <zephyr/fs/fs.h>

extern struct k_heap igc_heap;

LOG_MODULE_REGISTER(pump, CONFIG_IGC_FLOWERBED_LOG_LEVEL);

static sys_dlist_t pump_list = SYS_DLIST_STATIC_INIT(&pump_list);

void pump_timer_expired(struct k_timer *timer) {
  struct pump_t *pump = k_timer_user_data_get(timer);
  pump_stop(pump);
}

void pump_timer_stopped(struct k_timer *timer) {
  struct pump_t *pump = k_timer_user_data_get(timer);
  pump_stop(pump); // Recursion
}

struct pump_t *pump_get_by_id(uint8_t id)
{
  struct pump_t * p_peek;
  SYS_DLIST_FOR_EACH_CONTAINER(&pump_list, p_peek, node)
  {
    if (p_peek->power_output == id)
    {
      return p_peek;
    }
  }

  return NULL;
}

int pump_create(uint8_t power_output_id, struct pump_t **ret_pump)
{
  
  int err;

  if (power_output_id >= power_output_get_num())
  {
    return -2;
  }

  err = pump_load(power_output_id, NULL, true);
  if (err == 0)
  {
    return -3;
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

  sys_dlist_append(&pump_list, &pump->node);

  if (ret_pump != NULL)
  {
    *ret_pump = pump;
  }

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

  sys_dlist_remove(&pump->node);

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

int pump_wait(struct pump_t *pump, k_timeout_t timeout)
{
  struct k_poll_event evt;
  k_poll_event_init(&evt, 	K_POLL_STATE_SEM_AVAILABLE, K_POLL_MODE_NOTIFY_ONLY, &pump->sem);
  return k_poll(&evt, 1, timeout);
}

int pump_save(struct pump_t* pump)
{
  char filename[32];
  int err = create_object_file_path(pump->power_output, "p/", filename, sizeof(filename));
  if (err)
  {
    return err;
  }

  err = save_object(filename, pump, sizeof(struct pump_t), PUMP_FILE_VERSION);
  if (err)
  {
    LOG_ERR("Failed to write pump to file '%s', err = %d", filename, err);
    return -1;
  }

  return 0;
}
int pump_load(uint8_t id, struct pump_t** p, bool reload)
{
  struct pump_t *_p = pump_get_by_id(id);
  if (_p && !reload)
  {
    *p = _p;
    return 0;
  }

  struct pump_t *pump;

  int err = load_object_by_id(id, "p/", (void **) &pump, sizeof(struct pump_t), PUMP_FILE_VERSION);
  if (err)
  {
    LOG_ERR("Failed to load pump from file, err = %d", err);
    return -1;
  }

  if (p != NULL)
  {
    *p = pump;
  }

  if (_p)
  {
    pump_remove(_p);
  }

  k_timer_init(&pump->timer, pump_timer_expired, pump_timer_stopped);

  k_timer_user_data_set(&pump->timer, pump);

  k_sem_init(&pump->sem, 1, 1);

  sys_dlist_append(&pump_list, &pump->node);

  return 0;
}
int pump_delete(uint8_t id)
{
  char filename[32];
  int err = create_object_file_path(id, "p/", filename, sizeof(filename));
  if (err)
  {
    return err;
  }
  err = fs_unlink(filename);
  return err;
}

int pump_init_filesystem(void)
{
  char filename[32];
  create_object_dir_path("p", filename, sizeof(filename));

  int err = fs_mkdir(filename);
  if (!(err == 0 || err == -EEXIST))
  {
    LOG_ERR("Cannot open create directory '%s', err = %d", filename, err);
    return err;
  }
  return 0;
}