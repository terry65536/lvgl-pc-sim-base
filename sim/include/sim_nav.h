#pragma once

#include <stdbool.h>

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef lv_obj_t *(*sim_page_create_fn)(void);

/* 绑定主屏并立即显示。 */
void sim_nav_init(lv_obj_t *home);

/* 创建并压入一个新页面。 */
void sim_nav_push(sim_page_create_fn create);

/* 返回上一页；已在主屏时不做任何事。 */
void sim_nav_back(void);

/* 回到主屏并释放所有压入的页面。 */
void sim_nav_home(void);

bool sim_nav_can_back(void);

/* 回到主屏后打开指定页面，供 --page 使用。 */
void sim_nav_open(sim_page_create_fn create);

#ifdef __cplusplus
}
#endif
