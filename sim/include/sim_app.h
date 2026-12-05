#pragma once

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 由应用实现：可被 --page 直接打开的页面。 */
typedef struct {
    const char *name;  /* 命令行名称，例如 "about" */
    const char *title; /* 日志/调试用标题 */
    lv_obj_t *(*create)(void);
} sim_page_t;

/* 应用初始化，在显示、NVS 和输入设备就绪后调用一次。 */
void sim_app_init(lv_group_t *group);

/* 创建主屏，作为导航栈的根页面。 */
lv_obj_t *sim_app_home_create(void);

/* 返回可打开页面表；不需要 --page 功能时可返回 NULL。 */
const sim_page_t *sim_app_pages(int *count);

#ifdef __cplusplus
}
#endif
