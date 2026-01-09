#ifndef PRJ_TYPES_H
#define PRJ_TYPES_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
        PRJ_OK = 0,
        PRJ_ERR = -1,
        PRJ_EINVAL = -2,
        PRJ_EIO = -3,
        PRJ_ETIME = -4
} prj_rc_t;

#ifdef __cplusplus
}
#endif

#endif /* PRJ_TYPES_H */
