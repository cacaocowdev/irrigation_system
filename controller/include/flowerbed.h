#include "valve.h"
#include "soil_probe.h"
#include "common.h"

#ifndef __IGC_FLOWERBED_H__
#define __IGC_FLOWERBED_H__

#define FLOWERBED_FILE_VERSION 1

enum threshold_strategy_t 
{
  MIN,
  MAX,
  AVG
};

struct flowerbed_valve_t
{
  uint8_t valve_id;
  int8_t position;
};

#define FLOWERBED_VALVES_SIZE 5
#define FLOWERBED_PROBES_SIZE 5
struct flowerbed_t
{
  sys_dnode_t node;
  uint8_t id;
  uint8_t pump_id;
  uint16_t pump_duration;
  uint8_t soilprobes[FLOWERBED_PROBES_SIZE];
  struct flowerbed_valve_t valves[FLOWERBED_VALVES_SIZE];
  enum threshold_strategy_t threshold_strategy;
  uint16_t threshold;
};

struct flowerbed_t *flowerbed_get_by_id(uint8_t id);
int flowerbed_create(struct flowerbed_t **fb);
int flowerbed_add_valve(struct flowerbed_t *fb, uint8_t valve, int8_t valve_pos);
int flowerbed_remove_valve(struct flowerbed_t *fb, uint8_t valve);
int flowerbed_add_soil_probe(struct flowerbed_t *fb, uint8_t probe);
int flowerbed_remove_soil_probe(struct flowerbed_t *fb, uint8_t probe);
int flowerbed_calculate_soil_readout(struct flowerbed_t *fb, uint16_t *measurements, size_t size, uint16_t *measurement);
int flowerbed_read_soil_humidity(struct flowerbed_t *fb, uint16_t *measurement);
int flowerbed_prepare_valves(struct flowerbed_t *fb);
int flowerbed_remove(struct flowerbed_t* fb);
int flowerbed_save(struct flowerbed_t* fb);
int flowerbed_load(uint8_t id, struct flowerbed_t** fb, bool reload);
int flowerbed_delete(uint8_t id);
int flowerbed_restore_id_count(void);

#endif // __IGC_FLOWERBED_H__