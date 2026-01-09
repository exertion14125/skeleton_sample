#include <stdio.h>
#include <string.h>

#include "prj_uart.h"
#include "prj_add_engine.h"

int main(int argc, char **argv)
{
        const char *dev = "/dev/ttyS1";
        prj_uart_cfg_t cfg;
        uart_ra_t *uart = NULL;
        add_engine_t *eng = NULL;
        int a, b, sum;
        char line[128];
        int n;

        if (argc >= 2)
                dev = argv[1];

        memset(&cfg, 0, sizeof(cfg));
        cfg.dev_path = dev;
        cfg.baud = 57600;
        cfg.databits = 8;
        cfg.parity_none = 1;
        cfg.vmin = 0;
        cfg.vtime = 1;

        if (uart_ra_create(&uart, &cfg) != PRJ_OK) {
                fprintf(stderr, "uart_ra_create 실패\n");
                return 1;
        }

        if (add_engine_create(&eng) != PRJ_OK) {
                fprintf(stderr, "add_engine_create 실패\n");
                uart_ra_destroy(uart);
                return 1;
        }

        printf("입력: a b > ");
        fflush(stdout);
        if (scanf("%d %d", &a, &b) != 2) {
                fprintf(stderr, "입력 파싱 실패\n");
                add_engine_destroy(eng);
                uart_ra_destroy(uart);
                return 2;
        }

        if (add_engine_add(eng, a, b, &sum) != PRJ_OK) {
                fprintf(stderr, "연산 실패\n");
                add_engine_destroy(eng);
                uart_ra_destroy(uart);
                return 3;
        }

        n = snprintf(line, sizeof(line), "%d+%d=%d\n", a, b, sum);
        uart_ra_write(uart, line, (size_t)n);
        printf("UART 전송: %s", line);

        add_engine_destroy(eng);
        uart_ra_destroy(uart);
        return 0;
}
