#ifndef __IGC_POWER_BOARD_H__
#define __IGC_POWER_BOARD_H__

enum power_board_rail_t {
    V12_RAIL,
    V24_RAIL
};

struct power_board_status_t {
  bool rail_v12 : 1;
  bool rail_v24 : 1;
  bool stats0 : 1;
  bool stats1 : 1;
  bool ch_term_en : 1;
  bool bat_bal_pwm : 1;
  bool bat_bal_en : 1;
  bool bat_sel_en : 1;
  unsigned int bat_sel : 3;
};

enum power_board_adc_port_t {
  BATTERY_CELL,
  BATTERY_PACK
};

int power_board_select_battery(struct device *dev, int port);
int power_board_read_adc(struct device *dev, enum power_board_adc_port_t port, uint16_t *measurement);
int power_board_balancer_enable(struct device *dev, bool state);
int power_board_rail_enable(struct device *dev, enum power_board_rail_t rail, bool state);
int power_board_status(struct device *dev, struct power_board_status_t *status);

#endif // __IGC_POWER_BOARD_H__