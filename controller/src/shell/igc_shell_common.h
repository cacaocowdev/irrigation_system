#include <zephyr/drivers/rtc.h>
#include "common.h"

#ifndef IGC_SHELL_COMMON_H_
#define IGC_SHELL_COMMON_H_

#define ASSERT_SHELL_ERROR(msg, args...) if (err) {\
  shell_error(sh, msg __VA_OPT__(,) args); \
  return 0; \
}

#ifdef __cplusplus
extern "C" {
#endif
error_t parseInt(char *start, uint8_t *value);
error_t parseInt16(char *start, uint16_t *value);
uint16_t getRtcTimeMask(struct rtc_time *time);

#ifdef __cplusplus
}
#endif

#endif // IGC_SHELL_COMMON_H_