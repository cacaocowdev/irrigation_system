#include <zephyr/kernel.h>
#include <zephyr/modbus/modbus.h>
#include "igc_modbus.h"

#define MODBUS_NODE DT_COMPAT_GET_ANY_STATUS_OKAY(zephyr_modbus_serial)

static int client_iface;

const static struct modbus_iface_param client_param = {
  .mode = MODBUS_MODE_RTU,
  .rx_timeout = 500000,
  .serial = {
    .baud = 19200,
    .parity = UART_CFG_PARITY_NONE,
    .stop_bits = UART_CFG_STOP_BITS_1,
  },
};

error_t init_modbus_client(void)
{
  const char iface_name[] = {DEVICE_DT_NAME(MODBUS_NODE)};

  client_iface = modbus_iface_get_by_name(iface_name);
  
  return modbus_init_client(client_iface, client_param);
}

error_t modbus_get_client(int *iface)
{
  *iface = client_iface;
  return 0;
}

//SYS_INIT(init_modbus_client, APPLICATION, 32);