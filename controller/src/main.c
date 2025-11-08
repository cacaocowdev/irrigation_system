#include <zephyr/types.h>
#include <zephyr/usb/usb_device.h>
#include <stm32u083xx.h>
#include <stm32u0xx_ll_usb.h>

#include <stdio.h>
#include <string.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/ring_buffer.h>

#include <zephyr/usb/usb_device.h>
#include <zephyr/usb/usbd.h>
#include <zephyr/logging/log.h>

const struct device *const uart_dev = DEVICE_DT_GET_ONE(zephyr_cdc_acm_uart);

void usb_status_cb_t(enum usb_dc_status_code cb_status, const uint8_t *param)
{
  int d = 0;
  for (int i = 0; i < 100; i++)
  {
    d = i * d;
  }
}

int main(void)
{
	int ret;

	if (!device_is_ready(uart_dev)) {
		return 0;
	}

/**
  USB_DRD_TypeDef *usbDev = USB_DRD_FS;

  USB_EPTypeDef ep_0 = {
    .num = 0,
    .is_in = 1;
    .is_stall = 0;
    .type = EP_TYPE_CTRL;
    .data_pid_start = ;
    .pmaadress = 0x80;
    .pmaaddr0 = ;
    .pmaaddr1 = ;
    .doublebuffer = 0;
    .maxpacket = ;
    .xfer_buff = ;
    .xfer_len = ;
    .xfer_count = ;
    .xfer_len_db = ;
    .xfer_fill_db = ;
  }; **/

  usb_dc_set_status_callback(usb_status_cb_t);

  int err = usb_enable(NULL);
  if (err)
  {
    return -2;
  }

	return 0;
}