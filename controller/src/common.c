#include <zephyr/kernel.h>
#include <string.h>
#include <zephyr/logging/log.h>
#include <zephyr/fs/fs.h>
#include "common.h"

LOG_MODULE_REGISTER(common, CONFIG_IGC_FLOWERBED_LOG_LEVEL);

extern struct fs_mount_t mp;
extern struct k_heap igc_heap;

int create_object_dir_path(char* dir, char* filename, size_t len)
{
  size_t buf_len = len;
  size_t pos = 0;
  strncpy(filename, mp.mnt_point, buf_len);
  pos = strlen(mp.mnt_point);
  buf_len -= pos;
  if (buf_len < 8)
  {
    return -1;
  }
  if (filename[pos-1] != '/')
  {
    filename[pos++] = '/';
    --buf_len;
  }
  strcpy(&filename[pos], dir);

  return 0;
}

int create_object_file_path(uint8_t id, const char* path, char* buf, size_t len)
{
  size_t buf_len = len;
  size_t pos = 0;
  strncpy(buf, mp.mnt_point, buf_len);
  pos = strlen(mp.mnt_point);
  buf_len -= pos;
  if (buf_len < 8)
  {
    return -1;
  }
  if (buf[pos-1] != '/')
  {
    buf[pos++] = '/';
    --buf_len;
  }
  strcpy(&buf[pos], path);
  pos += strlen(path);
  buf_len -= strlen(path);
  int ret = bin2hex(&id, 1, &buf[pos], buf_len);
  if (ret == 0)
  {
    return -2;
  }

  return 0;
}

int save_object(const char *filename, const void *buf, const size_t buf_len, const uint8_t file_version)
{
  struct fs_file_t zfp;
  fs_file_t_init(&zfp);

  int err = fs_open(&zfp, filename, FS_O_WRITE | FS_O_TRUNC | FS_O_CREATE);
  if (err)
  {
    return err;
  }

  uint8_t version = file_version;
  fs_write(&zfp, &version, 1);
  size_t written = fs_write(&zfp, buf, buf_len);
  if (written < buf_len)
  {
    LOG_ERR("Failed to write file '%s'", filename);
    err = -100;
  }

  int ret = fs_close(&zfp);
  if (ret)
  {
    LOG_ERR("Failed to close file handle, err = %d", ret);
  }

  return err;
}

int load_object(const char *filename, void *buf, const size_t buf_len, const uint8_t file_version)
{
  struct fs_file_t zfp;
  fs_file_t_init(&zfp);

  int err = fs_open(&zfp, filename, FS_O_READ);
  if (err)
  {
    return err;
  }

  uint8_t version;
  fs_read(&zfp, &version, 1);
  if (version != file_version)
  {
    LOG_ERR("Object has wrong version: %d", version);
    err = -100;
    goto cleanup;
  }
  size_t read = fs_read(&zfp, buf, buf_len);
  if (read < buf_len)
  {
    err = -200;
    goto cleanup;
  }

cleanup:

  int ret = fs_close(&zfp);
  if (ret)
  {
    LOG_ERR("Failed to close file handle, err = %d", ret);
  }

  return err;
}

int load_object_by_id(const uint8_t id, const char* dir, void **obj, const size_t obj_size, const uint8_t file_version)
{
  struct fs_file_t zfp;
  fs_file_t_init(&zfp);

  char filename[32];
  int err = create_object_file_path(id, dir, filename, sizeof(filename));
  if (err)
  {
    return err;
  }
  
  void *o = k_heap_alloc(&igc_heap, obj_size, K_NO_WAIT);
  if (o == NULL)
  {
    return -100;
  }

  err = load_object(filename, o, obj_size, file_version);
  if (err)
  {
    return err;
  }

  *obj = o;

  return 0;
}