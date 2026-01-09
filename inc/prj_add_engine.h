#ifndef PRJ_ADD_ENGINE_H
#define PRJ_ADD_ENGINE_H

#include "prj_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct add_engine_s add_engine_t;

prj_rc_t add_engine_create(add_engine_t **out);
void     add_engine_destroy(add_engine_t *e);

prj_rc_t add_engine_add(add_engine_t *e, int a, int b, int *out_sum);

#ifdef __cplusplus
}
#endif

#endif /* PRJ_ADD_ENGINE_H */
