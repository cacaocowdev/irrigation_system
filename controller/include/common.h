#ifndef __IGC_COMMON_H__
#define __IGC_COMMON_H__

typedef int error_t;

int create_object_dir_path(char* path, char* buf, size_t len);
int create_object_file_path(uint8_t id, const char* path, char* buf, size_t len);
int save_object(const char *filename, const void *buf, const size_t buf_len, const uint8_t file_version);
int load_object(const char *filename, void *buf, const size_t buf_len, const uint8_t file_version);
int load_object_by_id(const uint8_t id, const char* dir, void **obj, const size_t obj_size, const uint8_t file_version);

#endif // __IGC_COMMON_H__