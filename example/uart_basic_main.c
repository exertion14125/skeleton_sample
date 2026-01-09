#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "prj_uart.h"

int main(int argc, char **argv)
{
        const char *dev = "/dev/ttyS1";
        prj_uart_cfg_t cfg;
        uart_ra_t *ra = NULL;
        char buf[128];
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

        if (uart_ra_create(&ra, &cfg) != PRJ_OK) {
                fprintf(stderr, "uart_ra_create 실패\n");
                return 1;
        }

        /* write */
        uart_ra_write(ra, "HELLO\n", 6);

        /* read (100ms timeout) */
        n = uart_ra_read(ra, buf, sizeof(buf) - 1);
        if (n > 0) {
                buf[n] = '\0';
                printf("RX(%d): %s\n", n, buf);
        } else {
                printf("RX: (no data)\n");
        }

        uart_ra_destroy(ra);
        return 0;
}
