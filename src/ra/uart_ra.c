#include <stdlib.h>
#include "prj_uart.h"

struct uart_ra_s {
        uart_res_t *res;
};

prj_rc_t uart_ra_create(uart_ra_t **out_ra, const prj_uart_cfg_t *cfg)
{
        uart_ra_t *ra;
        prj_rc_t rc;

        if (!out_ra || !cfg)
                return PRJ_EINVAL;
        *out_ra = NULL;

        ra = (uart_ra_t*)calloc(1, sizeof(*ra));
        if (!ra)
                return PRJ_ERR;

        rc = uart_res_open(&ra->res, cfg);
        if (rc != PRJ_OK) {
                free(ra);
                return rc;
        }

        *out_ra = ra;
        return PRJ_OK;
}

void uart_ra_destroy(uart_ra_t *ra)
{
        if (!ra)
                return;
        uart_res_close(ra->res);
        free(ra);
}

int uart_ra_read(uart_ra_t *ra, void *buf, size_t len)
{
        if (!ra)
                return -1;
        return uart_res_read(ra->res, buf, len);
}

int uart_ra_write(uart_ra_t *ra, const void *buf, size_t len)
{
        if (!ra)
                return -1;
        return uart_res_write(ra->res, buf, len);
}


prj_rc_t uart_ra_set_read_timeout_ms(uart_ra_t *ra, int timeout_ms)
{
        if (!ra)
                return PRJ_EINVAL;
        return uart_res_set_read_timeout_ms(ra->res, timeout_ms);
}
