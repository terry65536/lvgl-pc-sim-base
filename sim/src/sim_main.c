#include "lvgl.h"
#include "hal/hal.h"

#include "sim_app.h"
#include "sim_input.h"
#include "sim_nav.h"

#include "nvs_flash.h"

#include <SDL.h>

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SIM_DEFAULT_WIDTH  240
#define SIM_DEFAULT_HEIGHT 320
#define SIM_DEFAULT_FRAMES 80
#define SIM_DEFAULT_BMP    "screenshot.bmp"

static int save_screen_bmp(lv_display_t *disp, const char *path)
{
    lv_draw_buf_t *db = lv_display_get_buf_active(disp);
    if (!db || !db->data) {
        printf("[sim] no active draw buffer\n");
        return -1;
    }

    int32_t w = (int32_t)db->header.w;
    int32_t h = (int32_t)db->header.h;
    uint32_t stride = db->header.stride;

    SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormatFrom(
        db->data, w, h, 32, (int)stride, SDL_PIXELFORMAT_ARGB8888);
    if (!surf) {
        printf("[sim] SDL_CreateRGBSurfaceWithFormatFrom failed: %s\n", SDL_GetError());
        return -1;
    }

    int rc = SDL_SaveBMP(surf, path);
    if (rc != 0) {
        printf("[sim] SDL_SaveBMP('%s') failed: %s\n", path, SDL_GetError());
    } else {
        printf("[sim] screenshot saved: %s (%dx%d)\n", path, w, h);
    }
    SDL_FreeSurface(surf);
    return rc;
}

static const sim_page_t *find_page(const char *name, int *count)
{
    int n = 0;
    const sim_page_t *pages = sim_app_pages(&n);
    if (count) *count = n;

    for (int i = 0; i < n; i++) {
        if (pages[i].name && strcmp(pages[i].name, name) == 0) return &pages[i];
    }
    return NULL;
}

static void print_pages(void)
{
    int n = 0;
    const sim_page_t *pages = sim_app_pages(&n);
    printf("home");
    for (int i = 0; i < n; i++) {
        if (pages[i].name) printf(" %s", pages[i].name);
    }
    printf("\n");
}

static bool open_page(const char *page)
{
    if (!page || !page[0] || strcmp(page, "home") == 0) return true;

    int n = 0;
    const sim_page_t *p = find_page(page, &n);
    if (!p) {
        printf("[sim] unknown page '%s', available:", page);
        const sim_page_t *pages = sim_app_pages(NULL);
        for (int i = 0; i < n; i++) {
            if (pages[i].name) printf(" %s", pages[i].name);
        }
        printf("\n");
        return false;
    }

    sim_nav_open(p->create);
    return true;
}

static int quit_requested(void)
{
    SDL_Event e;
    /* 只窥视不取出，避免与 LVGL 内置 SDL 事件处理抢事件（鼠标/键盘）。 */
    return SDL_PeepEvents(&e, 1, SDL_PEEKEVENT, SDL_QUIT, SDL_QUIT) > 0;
}

static void print_usage(void)
{
    printf("usage: sim.exe [--selftest N] [--screenshot PATH] [--page NAME] [--list-pages]\n");
    printf("  --selftest N     run N frames, then save a screenshot and exit\n");
    printf("  --screenshot P   screenshot path (default: %s)\n", SIM_DEFAULT_BMP);
    printf("  --page NAME      open a registered page after startup\n");
    printf("  --list-pages     print available page names and exit\n");
}

int main(int argc, char **argv)
{
    int selftest_frames = -1;
    const char *screenshot = NULL;
    const char *page = "home";

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--selftest") == 0 && i + 1 < argc) {
            selftest_frames = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc) {
            screenshot = argv[++i];
        } else if (strcmp(argv[i], "--page") == 0 && i + 1 < argc) {
            page = argv[++i];
        } else if (strcmp(argv[i], "--list-pages") == 0) {
            print_pages();
            return 0;
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage();
            return 0;
        } else {
            printf("[sim] unknown argument '%s'\n", argv[i]);
            print_usage();
            return 2;
        }
    }

    lv_init();

    lv_display_t *disp = sdl_hal_init(SIM_DEFAULT_WIDTH, SIM_DEFAULT_HEIGHT);
    if (!disp) {
        printf("[sim] sdl_hal_init failed\n");
        return 1;
    }

    nvs_flash_init();

    lv_group_t *group = lv_group_get_default();
    if (!group) {
        group = lv_group_create();
        lv_group_set_default(group);
    }

    sim_app_init(group);
    sim_input_init(group);
    sim_input_set_nav_cb(sim_nav_back, sim_nav_home);

    lv_obj_t *home = sim_app_home_create();
    if (!home) {
        printf("[sim] sim_app_home_create failed\n");
        return 1;
    }
    sim_nav_init(home);

    bool page_ok = open_page(page);
    if (!page_ok && (selftest_frames > 0 || screenshot)) return 2;

    if (selftest_frames > 0 || screenshot) {
        if (selftest_frames <= 0) selftest_frames = SIM_DEFAULT_FRAMES;

        for (int i = 0; i < selftest_frames; i++) {
            lv_timer_handler();
            SDL_Delay(10);
        }
        lv_refr_now(disp);

        const char *out = screenshot ? screenshot : SIM_DEFAULT_BMP;
        int rc = save_screen_bmp(disp, out);
        return rc == 0 ? 0 : 1;
    }

    while (!quit_requested()) {
        uint32_t sleep_ms = lv_timer_handler();
        if (sleep_ms == LV_NO_TIMER_READY) sleep_ms = LV_DEF_REFR_PERIOD;
        if (sleep_ms > 20) sleep_ms = 20;
        SDL_Delay(sleep_ms);
    }

    return 0;
}
