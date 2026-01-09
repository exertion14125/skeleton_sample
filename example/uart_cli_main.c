#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#include "prj_uart.h"

static int parse_hex_byte(const char *tok, unsigned char *out)
{
        unsigned int v;
        if (!tok || !out)
                return 0;
        if (sscanf(tok, "%x", &v) != 1)
                return 0;
        if (v > 0xFF)
                return 0;
        *out = (unsigned char)v;
        return 1;
}

int main(int argc, char **argv)
{
        const char *dev = "/dev/ttyS1";
        prj_uart_cfg_t cfg;
        uart_ra_t *ra = NULL;
        int timeout_ms = 100;
        char line[512];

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
        (void)uart_ra_set_read_timeout_ms(ra, timeout_ms);

        printf("=== UART CLI (RA 직접 사용) ===\n");
        printf("  set <ms>      : read timeout\n");
        printf("  read [n]      : read once\n");
        printf("  tx <hex...>   : send bytes\n");
        printf("  quit\n\n");

        while (1) {
                char cmd[32] = {0};
                char *p;

                printf("uart> ");
                fflush(stdout);

                if (!fgets(line, sizeof(line), stdin))
                        break;

                p = line;
                while (*p && isspace((unsigned char)*p)) p++;
                if (*p == '\0')
                        continue;

                if (sscanf(p, "%31s", cmd) != 1)
                        continue;

                if (strcmp(cmd, "quit") == 0) {
                        break;
                } else if (strcmp(cmd, "set") == 0) {
                        int ms;
                        if (sscanf(p, "%*s %d", &ms) != 1) {
                                printf("ERR: set <ms>\n");
                                continue;
                        }
                        timeout_ms = ms;
                        if (uart_ra_set_read_timeout_ms(ra, timeout_ms) != PRJ_OK) {
                                printf("ERR: apply\n");
                                continue;
                        }
                        printf("OK: timeout=%dms\n", timeout_ms);
                } else if (strcmp(cmd, "read") == 0) {
                        unsigned char buf[256];
                        int nbytes = 64;
                        int n, i;

                        (void)sscanf(p, "%*s %d", &nbytes);
                        if (nbytes <= 0) nbytes = 64;
                        if (nbytes > (int)sizeof(buf)) nbytes = (int)sizeof(buf);

                        n = uart_ra_read(ra, buf, (size_t)nbytes);
                        if (n < 0) {
                                printf("ERR: read\n");
                                continue;
                        }
                        if (n == 0) {
                                printf("RX: (no data) [timeout=%dms]\n", timeout_ms);
                                continue;
                        }
                        printf("RX(%d): ", n);
                        for (i = 0; i < n; i++) printf("%02X ", buf[i]);
                        printf("\n");
                } else if (strcmp(cmd, "tx") == 0) {
                        unsigned char out[256];
                        int outlen = 0;
                        char *save = NULL;
                        char *tok;

                        tok = strtok_r(p, " \t\r\n", &save); /* cmd */
                        tok = strtok_r(NULL, " \t\r\n", &save);

                        while (tok && outlen < (int)sizeof(out)) {
                                unsigned char b;
                                if (!parse_hex_byte(tok, &b)) {
                                        printf("ERR: hex token '%s'\n", tok);
                                        outlen = -1;
                                        break;
                                }
                                out[outlen++] = b;
                                tok = strtok_r(NULL, " \t\r\n", &save);
                        }

                        if (outlen <= 0) {
                                if (outlen == 0) printf("ERR: tx <hex...>\n");
                                continue;
                        }
                        if (uart_ra_write(ra, out, (size_t)outlen) < 0) {
                                printf("ERR: write\n");
                                continue;
                        }
                        printf("OK: TX %d bytes\n", outlen);
                } else {
                        printf("ERR: unknown\n");
                }
        }

        uart_ra_destroy(ra);
        return 0;
}
