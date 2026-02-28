#include "valve.h"
#include "soil_probe.h"
#include "common.h"

#ifndef __IGC_FLOWERBED_H__
#define __IGC_FLOWERBED_H__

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

#define FLOWERBED_VALVES_SIZE 10
#define FLOWERBED_PROBES_SIZE 10
struct flowerbed_t
{
  uint8_t id;
  uint8_t pump_id;
  uint8_t soilprobes[FLOWERBED_PROBES_SIZE];
  struct flowerbed_valve_t valves[FLOWERBED_VALVES_SIZE];
  enum threshold_strategy_t threshold_strategy;
  uint16_t threshold;
};

int flowerbed_create(struct flowerbed_t **fb);
int flowerbed_find_by_id(uint8_t id, struct flowerbed_t** fb);
int flowerbed_add_valve(struct flowerbed_t *fb, struct valve_t *valve, int8_t valve_pos);
int flowerbed_remove_valve(struct flowerbed_t *fb, struct valve_t *valve);
int flowerbed_add_soil_probe(struct flowerbed_t *fb, struct soil_probe_t *probe);
int flowerbed_remove_soil_probe(struct flowerbed_t *fb, struct soil_probe_t *probe);
int flowerbed_calculate_soil_readout(struct flowerbed_t *fb, uint16_t *measurements, size_t size, uint16_t *measurement);
int flowerbed_read_soil_humidity(struct flowerbed_t *fb, uint16_t *measurement);
int flowerbed_prepare_valves(struct flowerbed_t *fb);
int flowerbed_remove(struct flowerbed_t* fb);

#endif // __IGC_FLOWERBED_H__