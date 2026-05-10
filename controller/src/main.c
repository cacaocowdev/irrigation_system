#include <zephyr/types.h>
#include <stm32u083xx.h>

#include <stdio.h>
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/ring_buffer.h>

#include <zephyr/storage/disk_access.h>
#include <zephyr/fs/fs.h>

#if CONFIG_FILE_SYSTEM
#include <ff.h>
#endif

#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(igc_controller, LOG_LEVEL_INF);

#define HEAP_SIZE 512

K_HEAP_DEFINE(igc_heap, HEAP_SIZE);

int main(void)
{
	/*static FATFS fat_fs;
static struct fs_mount_t mp = {
	.type = FS_FATFS,
	.fs_data = &fat_fs,
	.flags = 0,
	.storage_dev = (void *)"EEPROM",
	.mnt_point = "/EEPROM:",
};*/
	LOG_INF("Main application");
	int ret = 0;

    if (disk_access_status("EEPROM") != DISK_STATUS_OK)
	{
		LOG_ERR("Disk not ready");
		return 0;
	}
	else
	{
		LOG_INF("Disk ready");
	}

    //ret = fs_mkfs(FS_FATFS, (uintptr_t) "EEPROM:", NULL, 0);

	if (ret < 0)
	{
		LOG_ERR("Format failed");
	}

//	ret = fs_mount(&mp);

	if (ret != 0)
	{
		LOG_ERR("Mount failed, err = %d", ret);
	}
	else
	{
		LOG_INF("Mounted filesystem");
	}

	return 0;
}