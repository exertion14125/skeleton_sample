#include <stdlib.h>
#include "prj_add_engine.h"

struct add_engine_s {
        int reserved;
};

prj_rc_t add_engine_create(add_engine_t **out)
{
        add_engine_t *e;

        if (!out)
                return PRJ_EINVAL;
        *out = NULL;

        e = (add_engine_t*)calloc(1, sizeof(*e));
        if (!e)
                return PRJ_ERR;

        *out = e;
        return PRJ_OK;
}

void add_engine_destroy(add_engine_t *e)
{
        free(e);
}

prj_rc_t add_engine_add(add_engine_t *e, int a, int b, int *out_sum)
{
        if (!e || !out_sum)
                return PRJ_EINVAL;
        *out_sum = a + b;
        return PRJ_OK;
}
