#include <stdio.h>
#include <string.h>
#include "prj_uart.h"

static int test_open_write_read(void)
{
        prj_uart_cfg_t cfg;
        uart_ra_t *ra = NULL;
        char buf[64];
        int n;

        memset(&cfg, 0, sizeof(cfg));
        cfg.dev_path = "MOCK";
        cfg.baud = 57600;
        cfg.databits = 8;
        cfg.parity_none = 1;
        cfg.vmin = 0;
        cfg.vtime = 1;

        if (uart_ra_create(&ra, &cfg) != PRJ_OK) {
                printf("FAIL: create\n");
                return 1;
        }

        if (uart_ra_write(ra, "PING\n", 5) != 5) {
                printf("FAIL: write\n");
                uart_ra_destroy(ra);
                return 2;
        }

        n = uart_ra_read(ra, buf, sizeof(buf)-1);
        if (n <= 0) {
                printf("FAIL: read\n");
                uart_ra_destroy(ra);
                return 3;
        }
        buf[n] = '\0';

        if (strcmp(buf, "OK\n") != 0) {
                printf("FAIL: rx mismatch: '%s'\n", buf);
                uart_ra_destroy(ra);
                return 4;
        }

        uart_ra_destroy(ra);
        printf("PASS: test_open_write_read");
        return 0;
}

static int test_set_timeout(void)
{
        prj_uart_cfg_t cfg;
        uart_ra_t *ra = NULL;

        memset(&cfg, 0, sizeof(cfg));
        cfg.dev_path = "MOCK";
        cfg.baud = 57600;
        cfg.databits = 8;
        cfg.parity_none = 1;
        cfg.vmin = 0;
        cfg.vtime = 1;

        if (uart_ra_create(&ra, &cfg) != PRJ_OK) {
                printf("FAIL: create");
                return 1;
        }

        if (uart_ra_set_read_timeout_ms(ra, 400) != PRJ_OK) {
                printf("FAIL: set timeout");
                uart_ra_destroy(ra);
                return 2;
        }

        uart_ra_destroy(ra);
        printf("PASS: test_set_timeout");
        return 0;
}

int main(void)
{
        int rc = 0;
        rc |= test_open_write_read();
        rc |= test_set_timeout();
        return rc;
}
