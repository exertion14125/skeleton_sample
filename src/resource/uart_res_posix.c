#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>

#include "prj_uart.h"

struct uart_res_s {
        int fd;
};

static speed_t _baud_to_speed(int baud)
{
        switch (baud) {
        case 9600: return B9600;
        case 19200: return B19200;
        case 38400: return B38400;
        case 57600: return B57600;
        case 115200: return B115200;
        default: return B57600; /* 운영 기본 */
        }
}

prj_rc_t uart_res_open(uart_res_t **out_res, const prj_uart_cfg_t *cfg)
{
        struct termios tio;
        uart_res_t *r;

        if (!out_res || !cfg || !cfg->dev_path)
                return PRJ_EINVAL;

        *out_res = NULL;

        r = (uart_res_t*)calloc(1, sizeof(*r));
        if (!r)
                return PRJ_ERR;

        r->fd = open(cfg->dev_path, O_RDWR | O_NOCTTY);
        if (r->fd < 0) {
                free(r);
                return PRJ_EIO;
        }

        memset(&tio, 0, sizeof(tio));
        tio.c_cflag = CLOCAL | CREAD;

        if (cfg->databits == 8) tio.c_cflag |= CS8;
        else if (cfg->databits == 7) tio.c_cflag |= CS7;
        else tio.c_cflag |= CS8;

        /* parity: 여기서는 "IGNPAR" 기반의 가장 단순한 설정 */
        if (cfg->parity_none) {
                tio.c_iflag = IGNPAR;
        } else {
                tio.c_iflag = IGNPAR;
        }

        tio.c_oflag = 0;
        tio.c_lflag = 0; /* raw */

        tio.c_cc[VMIN]  = (cc_t)cfg->vmin;
        tio.c_cc[VTIME] = (cc_t)cfg->vtime;

        cfsetispeed(&tio, _baud_to_speed(cfg->baud));
        cfsetospeed(&tio, _baud_to_speed(cfg->baud));

        tcflush(r->fd, TCIFLUSH);
        if (tcsetattr(r->fd, TCSANOW, &tio) != 0) {
                close(r->fd);
                free(r);
                return PRJ_EIO;
        }

        *out_res = r;
        return PRJ_OK;
}

void uart_res_close(uart_res_t *res)
{
        if (!res)
                return;
        if (res->fd >= 0)
                close(res->fd);
        free(res);
}

int uart_res_read(uart_res_t *res, void *buf, size_t len)
{
        if (!res || res->fd < 0 || !buf)
                return -1;
        return (int)read(res->fd, buf, len);
}

int uart_res_write(uart_res_t *res, const void *buf, size_t len)
{
        if (!res || res->fd < 0 || !buf)
                return -1;
        return (int)write(res->fd, buf, len);
}


static int _ms_to_vtime_100ms(int ms)
{
        int v;
        if (ms <= 0)
                return 0;
        v = (ms + 99) / 100; /* round-up */
        if (v > 255)
                v = 255;
        return v;
}

prj_rc_t uart_res_set_read_timeout_ms(uart_res_t *res, int timeout_ms)
{
        struct termios tio;
        if (!res || res->fd < 0)
                return PRJ_EINVAL;

        if (tcgetattr(res->fd, &tio) != 0)
                return PRJ_EIO;

        tio.c_cc[VMIN]  = 0;
        tio.c_cc[VTIME] = (cc_t)_ms_to_vtime_100ms(timeout_ms);

        if (tcsetattr(res->fd, TCSANOW, &tio) != 0)
                return PRJ_EIO;

        return PRJ_OK;
}
