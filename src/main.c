#include <stdio.h>
#include <stdlib.h>

#include "prj_app_mgr.h"

int main(int argc, char **argv)
{
        const char *dev = "/dev/ttyS1";
        app_mgr_t *mgr = NULL;
        prj_rc_t rc;

        if (argc >= 2)
                dev = argv[1];

        rc = app_mgr_create(&mgr, dev);
        if (rc != PRJ_OK) {
                fprintf(stderr, "app_mgr_create 실패(rc=%d)\n", (int)rc);
                return 1;
        }

        /* 기본은 CLI */
        rc = app_mgr_run_cli(mgr);

        app_mgr_destroy(mgr);
        return (rc == PRJ_OK) ? 0 : 2;
}
