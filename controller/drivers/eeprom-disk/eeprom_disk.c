#include <string.h>
#include <zephyr/types.h>
#include <zephyr/drivers/disk.h>
#include <zephyr/drivers/eeprom.h>
#include <errno.h>
#include <zephyr/init.h>
#include <zephyr/device.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/eeprom.h>

LOG_MODULE_REGISTER(eepromdisk, CONFIG_EEPROMDISK_LOG_LEVEL);

#define DT_DRV_COMPAT zephyr_eeprom_disk

struct eeprom_disk_data {
	struct disk_info info;
};

struct eeprom_disk_config {
    const struct device *eeprom;
	const size_t sector_size;
	const size_t sector_count;
};

int disk_eeprom_access_status(struct disk_info *disk)
{
    if (!device_is_ready(disk->dev))
	{
		return DISK_STATUS_UNINIT;
	}

    return DISK_STATUS_OK;
}
int disk_eeprom_access_read(struct disk_info *disk, uint8_t *data_buf, uint32_t start_sector, uint32_t num_sector)
{
	const struct eeprom_disk_config *config = disk->dev->config;

	return eeprom_read(config->eeprom, config->sector_size * start_sector, data_buf, config->sector_size * num_sector);
}
int disk_eeprom_access_write(struct disk_info *disk, const uint8_t *data_buf, uint32_t start_sector, uint32_t num_sector)
{
	const struct eeprom_disk_config *config = disk->dev->config;

    return eeprom_write(config->eeprom, config->sector_size * start_sector, data_buf, config->sector_size * num_sector);
}
int disk_eeprom_access_erase(struct disk_info *disk, uint32_t start_sector, uint32_t num_sector)
{
    return 0;
}
int disk_eeprom_access_ioctl(struct disk_info *disk, uint8_t cmd, void *buff)
{
	const struct eeprom_disk_config *config = disk->dev->config;

	switch (cmd)
	{
	  case DISK_IOCTL_GET_SECTOR_COUNT:
		*(uint32_t *)buff = config->sector_count;
		break;
	  case DISK_IOCTL_GET_SECTOR_SIZE:
		*(uint32_t *)buff = config->sector_size;
		break;
      case DISK_IOCTL_GET_ERASE_BLOCK_SZ:
    	*(uint16_t *)buff  = config->sector_size;
    	break;
	  case DISK_IOCTL_CTRL_SYNC:
      case DISK_IOCTL_CTRL_INIT:
      case DISK_IOCTL_CTRL_DEINIT:
		break;
	default:
		return -EINVAL;
	}
    return 0;
}

int disk_eeprom_access_init(struct disk_info *disk)
{
	LOG_INF("Init eeprom disk");
    return disk_eeprom_access_ioctl(disk, DISK_IOCTL_CTRL_INIT, NULL);
}

int disk_eeprom_init(const struct device *dev)
{
	struct disk_info *info = dev->data;

    info->dev = dev;

	LOG_INF("return register %d ", disk_access_register(info));

	return 0; //
}

static const struct disk_operations eeprom_disk_ops = {
	.init = disk_eeprom_access_init,
	.status = disk_eeprom_access_status,
	.read = disk_eeprom_access_read,
	.write = disk_eeprom_access_write,
	.erase = disk_eeprom_access_erase,
	.ioctl = disk_eeprom_access_ioctl,
};

#define DT_DRV_COMPAT zephyr_eeprom_disk

#define EEPROM_DEVICE_DEFINE(n)							\
    static struct eeprom_disk_config disk_config_##n = {				\
		.sector_size = DT_INST_PROP(n, sector_size),				\
		.sector_count = DT_INST_PROP(n, sector_count),				\
		.eeprom = DEVICE_DT_GET(DT_INST_PARENT(n)), \
	};   \
											\
	static struct disk_info disk_info_##n  = {					\
        .dev = DEVICE_DT_INST_GET(n),  \
		.name = DT_INST_PROP(n, disk_name),					\
		.ops = &eeprom_disk_ops,							\
	};										\
											\
	DEVICE_DT_INST_DEFINE(n, disk_eeprom_init, NULL,					\
			      &disk_info_##n, &disk_config_##n,				\
			      POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEVICE,		\
			      &eeprom_disk_ops);

DT_INST_FOREACH_STATUS_OKAY(EEPROM_DEVICE_DEFINE)