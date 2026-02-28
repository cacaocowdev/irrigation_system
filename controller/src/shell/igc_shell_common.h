#include "common.h"

#ifndef IGC_SHELL_COMMON_H_
#define IGC_SHELL_COMMON_H_

#ifdef __cplusplus
extern "C" {
#endif
error_t parseInt(char *start, uint8_t *value);
error_t parseInt16(char *start, uint16_t *value);

#ifdef __cplusplus
}
#endif

#endif // IGC_SHELL_COMMON_H_