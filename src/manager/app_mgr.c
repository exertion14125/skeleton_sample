#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "prj_app_mgr.h"
#include "prj_add_engine.h"
#include "prj_uart.h"

struct app_mgr_s {
        uart_ra_t      *uart;
        add_engine_t   *eng;
        prj_uart_cfg_t  uart_cfg;
        int             read_timeout_ms;
};

static void _default_uart_cfg(prj_uart_cfg_t *cfg, const char *dev)
{
        memset(cfg, 0, sizeof(*cfg));
        cfg->dev_path = dev;
        cfg->baud = 57600;
        cfg->databits = 8;
        cfg->parity_none = 1;  /* IGNPAR */
        cfg->vmin = 0;
        cfg->vtime = 1;        /* 100ms */
}

static void _trim(char *s)
{
        char *p;
        size_t n;

        if (!s)
                return;

        /* leading */
        while (*s && isspace((unsigned char)*s))
                s++;

        /* trailing */
        n = strlen(s);
        while (n > 0 && isspace((unsigned char)s[n-1])) {
                s[n-1] = '\0';
                n--;
        }

        /* compact to beginning if needed */
        p = s;
        (void)p;
}

static int _parse_hex_byte(const char *tok, unsigned char *out)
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

prj_rc_t app_mgr_create(app_mgr_t **out_mgr, const char *uart_dev)
{
        app_mgr_t *m;
        prj_rc_t rc;

        if (!out_mgr || !uart_dev)
                return PRJ_EINVAL;
        *out_mgr = NULL;

        m = (app_mgr_t*)calloc(1, sizeof(*m));
        if (!m)
                return PRJ_ERR;

        _default_uart_cfg(&m->uart_cfg, uart_dev);
        m->read_timeout_ms = 100;

        rc = uart_ra_create(&m->uart, &m->uart_cfg);
        if (rc != PRJ_OK) {
                free(m);
                return rc;
        }

        rc = add_engine_create(&m->eng);
        if (rc != PRJ_OK) {
                uart_ra_destroy(m->uart);
                free(m);
                return rc;
        }

        /* 명시적으로 read 타임아웃 적용 */
        (void)uart_ra_set_read_timeout_ms(m->uart, m->read_timeout_ms);

        *out_mgr = m;
        return PRJ_OK;
}

void app_mgr_destroy(app_mgr_t *mgr)
{
        if (!mgr)
                return;
        add_engine_destroy(mgr->eng);
        uart_ra_destroy(mgr->uart);
        free(mgr);
}

/* 기존 "1회 실행"은 스터디 편의상 유지: add 명령 1회로 간주 */
prj_rc_t app_mgr_run_once(app_mgr_t *mgr)
{
        int a, b, sum;
        char line[128];
        int n;
        prj_rc_t rc;

        if (!mgr)
                return PRJ_EINVAL;

        printf("입력: a b (예: 10 20) > ");
        fflush(stdout);

        if (scanf("%d %d", &a, &b) != 2) {
                fprintf(stderr, "입력 파싱 실패\n");
                return PRJ_EINVAL;
        }

        rc = add_engine_add(mgr->eng, a, b, &sum);
        if (rc != PRJ_OK)
                return rc;

        n = snprintf(line, sizeof(line), "%d+%d=%d\n", a, b, sum);
        if (n <= 0)
                return PRJ_ERR;

        if (uart_ra_write(mgr->uart, line, (size_t)n) < 0)
                return PRJ_EIO;

        printf("UART 전송: %s", line);
        return PRJ_OK;
}

/* 스터디용 CLI: set/read/tx/add */
prj_rc_t app_mgr_run_cli(app_mgr_t *mgr)
{
        char line[512];

        if (!mgr)
                return PRJ_EINVAL;

        printf("\n=== CLI ===\n");
        printf("  add <a> <b>          : 덧셈 후 UART로 전송\n");
        printf("  set read <ms>        : read 타임아웃(ms) 변경 (예: 200, 400, 1000)\n");
        printf("  read [nbytes]        : UART read 1회 (기본 64)\n");
        printf("  tx <hex...>          : hex 바이트 전송 (예: tx 01 03 00 00 00 02 C4 0B)\n");
        printf("  quit                 : 종료\n\n");

        while (1) {
                char *p;
                char cmd[32] = {0};

                printf("cmd> ");
                fflush(stdout);

                if (!fgets(line, sizeof(line), stdin))
                        break;

                /* remove leading/trailing spaces */
                p = line;
                while (*p && isspace((unsigned char)*p)) p++;
                if (*p == '\0')
                        continue;

                if (sscanf(p, "%31s", cmd) != 1)
                        continue;

                if (strcmp(cmd, "quit") == 0 || strcmp(cmd, "exit") == 0) {
                        break;
                } else if (strcmp(cmd, "add") == 0) {
                        int a, b, sum;
                        int n;
                        char out[128];

                        if (sscanf(p, "%*s %d %d", &a, &b) != 2) {
                                printf("ERR: add <a> <b>\n");
                                continue;
                        }

                        if (add_engine_add(mgr->eng, a, b, &sum) != PRJ_OK) {
                                printf("ERR: engine\n");
                                continue;
                        }

                        n = snprintf(out, sizeof(out), "%d+%d=%d\n", a, b, sum);
                        if (n <= 0) {
                                printf("ERR: snprintf\n");
                                continue;
                        }
                        if (uart_ra_write(mgr->uart, out, (size_t)n) < 0) {
                                printf("ERR: uart write\n");
                                continue;
                        }
                        printf("OK: UART TX: %s", out);
                } else if (strcmp(cmd, "set") == 0) {
                        char sub1[32]={0}, sub2[32]={0};
                        int ms = 0;
                        if (sscanf(p, "%*s %31s %31s %d", sub1, sub2, &ms) != 3) {
                                printf("ERR: set read <ms>\n");
                                continue;
                        }
                        if (strcmp(sub1, "read") != 0) {
                                printf("ERR: set read <ms>\n");
                                continue;
                        }
                        if (ms < 0) ms = 0;
                        mgr->read_timeout_ms = ms;
                        if (uart_ra_set_read_timeout_ms(mgr->uart, ms) != PRJ_OK) {
                                printf("ERR: apply timeout\n");
                                continue;
                        }
                        printf("OK: read timeout = %d ms\n", ms);
                } else if (strcmp(cmd, "read") == 0 || strcmp(cmd, "rx") == 0) {
                        int nbytes = 64;
                        unsigned char buf[256];
                        int n, i;

                        (void)sscanf(p, "%*s %d", &nbytes);
                        if (nbytes <= 0) nbytes = 64;
                        if (nbytes > (int)sizeof(buf)) nbytes = (int)sizeof(buf);

                        n = uart_ra_read(mgr->uart, buf, (size_t)nbytes);
                        if (n < 0) {
                                printf("ERR: uart read\n");
                                continue;
                        }
                        if (n == 0) {
                                printf("RX: (no data) [timeout=%dms]\n", mgr->read_timeout_ms);
                                continue;
                        }

                        printf("RX(%d): ", n);
                        for (i = 0; i < n; i++)
                                printf("%02X ", buf[i]);
                        printf(" | ");
                        for (i = 0; i < n; i++) {
                                unsigned char c = buf[i];
                                putchar((c >= 32 && c <= 126) ? c : '.');
                        }
                        printf("\n");
                } else if (strcmp(cmd, "tx") == 0) {
                        /* token 기반 파싱 */
                        unsigned char out[256];
                        int outlen = 0;
                        char *save = NULL;
                        char *tok;

                        /* 첫 토큰(cmd) 스킵 */
                        tok = strtok_r(p, " \t\r\n", &save);
                        tok = strtok_r(NULL, " \t\r\n", &save);

                        while (tok && outlen < (int)sizeof(out)) {
                                unsigned char b;
                                if (!_parse_hex_byte(tok, &b)) {
                                        printf("ERR: hex token '%s'\n", tok);
                                        outlen = -1;
                                        break;
                                }
                                out[outlen++] = b;
                                tok = strtok_r(NULL, " \t\r\n", &save);
                        }

                        if (outlen <= 0) {
                                if (outlen == 0)
                                        printf("ERR: tx <hex...>\n");
                                continue;
                        }

                        if (uart_ra_write(mgr->uart, out, (size_t)outlen) < 0) {
                                printf("ERR: uart write\n");
                                continue;
                        }
                        printf("OK: TX %d bytes\n", outlen);
                } else {
                        printf("ERR: unknown cmd: %s\n", cmd);
                }
        }

        return PRJ_OK;
}
