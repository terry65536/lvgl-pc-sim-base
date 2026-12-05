#include "sim_input.h"

#include "lvgl.h"
#include <SDL.h>

/* 键盘映射（10ms 轮询，由 lv_timer 驱动）：
 *   上/W、下/S                  -> LVGL 上/下
 *   Enter / Space / 右/D        -> 确认
 *   Esc / 左/A / B              -> 返回；长按 600ms 回主屏
 *   N                           -> KEY2
 * 游戏模式下只更新 sim_input_raw()，不向 LVGL 发送方向/确认键。
 */

static lv_indev_t *s_indev = NULL;
static lv_timer_t *s_timer = NULL;

static volatile uint32_t s_active_key = 0;
static volatile uint32_t s_raw = 0;
static volatile bool     s_ok_down = false;
static volatile bool     s_game_mode = false;
static uint32_t          s_last_key = 0;

static bool s_back_held = false;
static bool s_home_fired = false;
static uint32_t s_back_t0 = 0;

static void (*s_back_cb)(void) = NULL;
static void (*s_home_cb)(void) = NULL;

#define SIM_BACK_LONG_MS 600

static void indev_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    uint32_t k = s_active_key;
    if (k) {
        s_last_key = k;
        data->key = k;
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->key = s_last_key;
        data->state = LV_INDEV_STATE_RELEASED;
    }
    data->continue_reading = false;
}

static bool kd(const Uint8 *keys, SDL_Scancode sc)
{
    return keys && keys[sc] != 0;
}

static void input_tick(lv_timer_t *t)
{
    (void)t;
    const Uint8 *keys = SDL_GetKeyboardState(NULL);

    bool up    = kd(keys, SDL_SCANCODE_UP)    || kd(keys, SDL_SCANCODE_W);
    bool down  = kd(keys, SDL_SCANCODE_DOWN)  || kd(keys, SDL_SCANCODE_S);
    bool left  = kd(keys, SDL_SCANCODE_LEFT)  || kd(keys, SDL_SCANCODE_A);
    bool right = kd(keys, SDL_SCANCODE_RIGHT) || kd(keys, SDL_SCANCODE_D);
    bool enter = kd(keys, SDL_SCANCODE_RETURN) || kd(keys, SDL_SCANCODE_KP_ENTER) ||
                 kd(keys, SDL_SCANCODE_SPACE);
    bool back  = kd(keys, SDL_SCANCODE_ESCAPE) || left || kd(keys, SDL_SCANCODE_B);
    bool key2  = kd(keys, SDL_SCANCODE_N);

    uint32_t raw = 0;
    if (up)    raw |= SIM_KEY_UP;
    if (down)  raw |= SIM_KEY_DOWN;
    if (left)  raw |= SIM_KEY_LEFT;
    if (right) raw |= SIM_KEY_RIGHT;
    if (enter || right) raw |= SIM_KEY_CENTER;
    if (back)  raw |= SIM_KEY_KEY1;
    if (key2)  raw |= SIM_KEY_KEY2;
    s_raw = raw;

    uint32_t now = lv_tick_get();
    if (back && !s_back_held) {
        s_back_held = true;
        s_home_fired = false;
        s_back_t0 = now;
    } else if (back && s_back_held && !s_home_fired &&
               (uint32_t)(now - s_back_t0) >= SIM_BACK_LONG_MS) {
        s_home_fired = true;
        if (s_home_cb) s_home_cb();
    } else if (!back && s_back_held) {
        s_back_held = false;
        if (!s_home_fired && !s_game_mode && s_back_cb) s_back_cb();
    }

    bool ok = enter || right;
    s_ok_down = ok;

    uint32_t key = 0;
    if (!s_game_mode) {
        if (ok)         key = LV_KEY_ENTER;
        else if (up)    key = LV_KEY_UP;
        else if (down)  key = LV_KEY_DOWN;
    }
    s_active_key = key;
}

esp_err_t sim_input_init(lv_group_t *group)
{
    if (s_indev) {
        if (group) lv_indev_set_group(s_indev, group);
        return ESP_OK;
    }

    s_indev = lv_indev_create();
    if (!s_indev) return ESP_ERR_NO_MEM;

    lv_indev_set_type(s_indev, LV_INDEV_TYPE_KEYPAD);
    lv_indev_set_read_cb(s_indev, indev_read_cb);
    if (group) lv_indev_set_group(s_indev, group);

    if (!s_timer) s_timer = lv_timer_create(input_tick, 10, NULL);
    return ESP_OK;
}

bool sim_input_ok_down(void)
{
    return s_ok_down;
}

void sim_input_set_nav_cb(void (*back_cb)(void), void (*home_cb)(void))
{
    s_back_cb = back_cb;
    s_home_cb = home_cb;
}

uint32_t sim_input_raw(void)
{
    return s_raw;
}

void sim_input_set_game_mode(bool on)
{
    s_game_mode = on;
    if (on) s_active_key = 0;
}

bool sim_input_game_mode(void)
{
    return s_game_mode;
}
