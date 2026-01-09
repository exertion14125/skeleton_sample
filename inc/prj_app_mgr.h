#ifndef PRJ_APP_MGR_H
#define PRJ_APP_MGR_H

#include "prj_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct app_mgr_s app_mgr_t;

/*
 * Client(main) -> Manager
 *  - Manager는 정책/흐름만
 *  - Engine은 순수 계산
 *  - UART 입출력은 RA/Resource로만
 */
prj_rc_t app_mgr_create(app_mgr_t **out_mgr, const char *uart_dev);
void     app_mgr_destroy(app_mgr_t *mgr);

/* stdin에서 a,b 입력 -> sum 계산 -> UART로 "a+b=sum\n" 전송 */
prj_rc_t app_mgr_run_once(app_mgr_t *mgr);


/* 스터디용 CLI (set/read/tx/add) */
prj_rc_t app_mgr_run_cli(app_mgr_t *mgr);
#ifdef __cplusplus
}
#endif

#endif /* PRJ_APP_MGR_H */
