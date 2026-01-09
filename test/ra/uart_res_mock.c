#include <stdlib.h>
#include <string.h>
#include "prj_uart.h"

/*
 * RA_MOCK=1 일 때, 링크 우선순위로 이 파일이 uart_res_open/close/read/write를 제공하도록 구성합니다.
 * (CMake가 test/ra 아래의 소스들을 해당 테스트 타겟에 함께 링크)
 */
struct uart_res_s {
        char tx_buf[256];
        size_t tx_len;

        char rx_buf[256];
        size_t rx_len;
        size_t rx_pos;
};

prj_rc_t uart_res_open(uart_res_t **out_res, const prj_uart_cfg_t *cfg)
{
        (void)cfg;
        if (!out_res)
                return PRJ_EINVAL;

        *out_res = (uart_res_t*)calloc(1, sizeof(uart_res_t));
        if (!*out_res)
                return PRJ_ERR;

        /* 기본 RX 데이터(테스트용) */
        memcpy((*out_res)->rx_buf, "OK\n", 3);
        (*out_res)->rx_len = 3;
        return PRJ_OK;
}

void uart_res_close(uart_res_t *res)
{
        free(res);
}

int uart_res_read(uart_res_t *res, void *buf, size_t len)
{
        size_t remain;
        size_t n;

        if (!res || !buf)
                return -1;

        if (res->rx_pos >= res->rx_len)
                return 0;

        remain = res->rx_len - res->rx_pos;
        n = (len < remain) ? len : remain;
        memcpy(buf, res->rx_buf + res->rx_pos, n);
        res->rx_pos += n;
        return (int)n;
}

int uart_res_write(uart_res_t *res, const void *buf, size_t len)
{
        size_t room;

        if (!res || !buf)
                return -1;

        room = sizeof(res->tx_buf) - res->tx_len;
        if (len > room)
                len = room;

        memcpy(res->tx_buf + res->tx_len, buf, len);
        res->tx_len += len;

        return (int)len;
}


prj_rc_t uart_res_set_read_timeout_ms(uart_res_t *res, int timeout_ms)
{
        (void)res;
        (void)timeout_ms;
        return PRJ_OK;
}
