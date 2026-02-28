#include <zephyr/kernel.h>
#include "igc_shell_common.h"
#include <stdlib.h>

error_t parseInt(char *start, uint8_t *value)
{
  errno = 0;
  *value = strtol(start, NULL, 0) & 0xFF;
  if (errno)
  {
    return -1;
  }
  return 0;
}

error_t parseInt16(char *start, uint16_t *value)
{
  errno = 0;
  *value = strtol(start, NULL, 0) & 0xFFFF;
  if (errno)
  {
    return -1;
  }
  return 0;
}