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

#include <zephyr/sys/timeutil.h>
#include "igc_rtc.h"
#include "flowerbed.h"
#include "pump.h"

#if CONFIG_FILE_SYSTEM
#include <ff.h>
#endif

#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(igc_controller, LOG_LEVEL_INF);

K_HEAP_DEFINE(igc_heap, CONFIG_IGC_HEAP_SIZE);

static FATFS fat_fs;
struct fs_mount_t mp = {
	.type = FS_FATFS,
	.fs_data = &fat_fs,
	.flags = 0,
	.mnt_point = "/EEPROM:",
};
int main(void)
{

	LOG_INF("Main application");
	int ret = 0;

	static const char *disk_pdrv = "EEPROM";
		uint64_t memory_size_mb;
		uint32_t block_count;
		uint32_t block_size;

	if (disk_access_ioctl(disk_pdrv,
				DISK_IOCTL_CTRL_INIT, NULL) != 0) {
			LOG_ERR("Storage init ERROR!");
		}

		if (disk_access_ioctl(disk_pdrv,
				DISK_IOCTL_GET_SECTOR_COUNT, &block_count)) {
			LOG_ERR("Unable to get sector count");
		}
		LOG_INF("Block count %u", block_count);

		if (disk_access_ioctl(disk_pdrv,
				DISK_IOCTL_GET_SECTOR_SIZE, &block_size)) {
			LOG_ERR("Unable to get sector size");
		}
		printk("Sector size %u\n", block_size);

		memory_size_mb = (uint64_t)block_count * block_size;
		printk("Memory Size(KB) %u\n", (uint32_t)(memory_size_mb >> 10));
		if (disk_access_ioctl(disk_pdrv,
				DISK_IOCTL_CTRL_DEINIT, NULL) != 0) {
			LOG_ERR("Storage deinit ERROR!");
		}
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

	ret = fs_mount(&mp);

	if (ret != 0)
	{
		LOG_ERR("Mount failed, err = %d", ret);
	}
	else
	{
		LOG_INF("Mounted filesystem");
	}

	ret = flowerbed_restore_id_count();
	if (ret)
	{
		LOG_ERR("Failed to restore count, err = %d", ret);
	}

	pump_init_filesystem();

	// Read rtc time if set and set system clock
	struct rtc_time tm;
	ret = rtc_get_date_time(&tm);
	if (!ret) {
		struct timespec tp;
		tp.tv_sec = timeutil_timegm(rtc_time_to_tm(&tm));
		tp.tv_nsec = 0;

		ret = sys_clock_settime(SYS_CLOCK_REALTIME, &tp);
		if (ret) {
			LOG_ERR("Failed to set system time, err = %d", ret);
		} else {
			LOG_INF("Updated system time!");
		}
	}

	LOG_INF("Size of flowerbed:\t%d", sizeof(struct flowerbed_t));
	LOG_INF("Size of pump:\t%d", sizeof(struct pump_t));
	LOG_INF("Size of valve:\t%d", sizeof(struct valve_t));
	LOG_INF("Size of soil probe:\t%d", sizeof(struct soil_probe_t));
	LOG_INF("Size of sem:\t%d", sizeof(struct k_sem));
	LOG_INF("Size of timer:\t%d", sizeof(struct k_timer));


	return 0;
}