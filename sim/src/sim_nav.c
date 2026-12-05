#include "sim_nav.h"

#include <stddef.h>

#define SIM_NAV_MAX 16
#define SIM_NAV_ANIM_MS 80

static lv_obj_t *s_home = NULL;
static lv_obj_t *s_stack[SIM_NAV_MAX];
static int s_depth = 0;

static void delete_pushed(void)
{
    while (s_depth > 0) {
        lv_obj_t *screen = s_stack[--s_depth];
        if (screen) lv_obj_delete_async(screen);
    }
}

void sim_nav_init(lv_obj_t *home)
{
    s_home = home;
    s_depth = 0;
    if (s_home) lv_screen_load(s_home);
}

void sim_nav_push(sim_page_create_fn create)
{
    if (!create) return;

    lv_obj_t *screen = create();
    if (!screen) return;

    if (s_depth >= SIM_NAV_MAX) {
        lv_obj_delete(screen);
        return;
    }

    s_stack[s_depth++] = screen;
    lv_screen_load_anim(screen, LV_SCREEN_LOAD_ANIM_MOVE_LEFT, SIM_NAV_ANIM_MS, 0, false);
}

void sim_nav_back(void)
{
    if (s_depth <= 0) return;

    s_depth--;
    lv_obj_t *top = s_stack[s_depth];
    lv_obj_t *target = s_depth > 0 ? s_stack[s_depth - 1] : s_home;
    if (target) {
        /* auto_del 在动画结束后释放当前页面，避免动画过程中提前删除。 */
        lv_screen_load_anim(target, LV_SCREEN_LOAD_ANIM_MOVE_RIGHT, SIM_NAV_ANIM_MS, 0, true);
    } else if (top) {
        lv_obj_delete(top);
    }
}

void sim_nav_home(void)
{
    if (!s_home) return;
    if (s_depth == 0) {
        if (lv_screen_active() != s_home) lv_screen_load(s_home);
        return;
    }

    lv_obj_t *active = lv_screen_active();
    lv_screen_load_anim(s_home, LV_SCREEN_LOAD_ANIM_MOVE_RIGHT, SIM_NAV_ANIM_MS, 0, true);

    /* 当前页由 auto_del 释放，其余压栈页面异步释放。 */
    for (int i = 0; i < s_depth; i++) {
        if (s_stack[i] && s_stack[i] != active) lv_obj_delete_async(s_stack[i]);
    }
    s_depth = 0;
}

bool sim_nav_can_back(void)
{
    return s_depth > 0;
}

void sim_nav_open(sim_page_create_fn create)
{
    if (!create) return;
    delete_pushed();
    if (s_home) lv_screen_load(s_home);
    sim_nav_push(create);
}
