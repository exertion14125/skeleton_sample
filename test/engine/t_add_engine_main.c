#include <stdio.h>
#include "prj_add_engine.h"

static int test_add(void)
{
        add_engine_t *e = NULL;
        int sum = 0;

        if (add_engine_create(&e) != PRJ_OK) {
                printf("FAIL: create\n");
                return 1;
        }

        if (add_engine_add(e, 10, 20, &sum) != PRJ_OK) {
                printf("FAIL: add\n");
                add_engine_destroy(e);
                return 2;
        }

        add_engine_destroy(e);

        if (sum != 30) {
                printf("FAIL: expect 30 got %d\n", sum);
                return 3;
        }

        printf("PASS: test_add\n");
        return 0;
}

int main(void)
{
        return test_add();
}
