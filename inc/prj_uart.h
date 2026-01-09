#ifndef PRJ_UART_H
#define PRJ_UART_H

#include <stddef.h>
#include <stdint.h>
#include "prj_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct prj_uart_cfg_s {
        const char *dev_path;      /* e.g. "/dev/ttyS1" */
        int baud;                  /* e.g. 57600 */
        int databits;              /* 8 */
        int parity_none;           /* 1 => IGNPAR */
        int vmin;                  /* read() 최소 바이트 */
        int vtime;                 /* read() 타임아웃(0.1s 단위) */
} prj_uart_cfg_t;

/* Resource */
typedef struct uart_res_s uart_res_t;

prj_rc_t uart_res_open(uart_res_t **out_res, const prj_uart_cfg_t *cfg);
void     uart_res_close(uart_res_t *res);

int      uart_res_read(uart_res_t *res, void *buf, size_t len);   /* >=0 bytes, <0 on error */
int      uart_res_write(uart_res_t *res, const void *buf, size_t len);


/* Resource: 런타임 read 타임아웃(ms) 변경. (VTIME=ms/100 반올림) */
prj_rc_t uart_res_set_read_timeout_ms(uart_res_t *res, int timeout_ms);
/* RA */
typedef struct uart_ra_s uart_ra_t;

prj_rc_t uart_ra_create(uart_ra_t **out_ra, const prj_uart_cfg_t *cfg);
void     uart_ra_destroy(uart_ra_t *ra);

int      uart_ra_read(uart_ra_t *ra, void *buf, size_t len);
int      uart_ra_write(uart_ra_t *ra, const void *buf, size_t len);


/* RA: 런타임 read 타임아웃(ms) 변경 */
prj_rc_t uart_ra_set_read_timeout_ms(uart_ra_t *ra, int timeout_ms);
#ifdef __cplusplus
}
#endif

#endif /* PRJ_UART_H */
