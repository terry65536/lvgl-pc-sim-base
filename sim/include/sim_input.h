#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 原始按键位图，供游戏等需要直接读取按键的逻辑使用。 */
#define SIM_KEY_UP     (1u << 0)
#define SIM_KEY_DOWN   (1u << 1)
#define SIM_KEY_LEFT   (1u << 2)
#define SIM_KEY_RIGHT  (1u << 3)
#define SIM_KEY_CENTER (1u << 4)
#define SIM_KEY_KEY1   (1u << 5)
#define SIM_KEY_KEY2   (1u << 6)
#define SIM_KEY_BACK   SIM_KEY_KEY1

/* 创建键盘 indev，并启动 10ms 轮询定时器。 */
esp_err_t sim_input_init(lv_group_t *group);

/* 返回键短按回调、返回键长按回主屏回调。 */
void sim_input_set_nav_cb(void (*back_cb)(void), void (*home_cb)(void));

/* 当前按下的原始按键位图。 */
uint32_t sim_input_raw(void);

/* 确认键当前是否按下。 */
bool sim_input_ok_down(void);

/* 游戏模式下只更新原始键值，不向 LVGL 发送方向/确认键。 */
void sim_input_set_game_mode(bool on);
bool sim_input_game_mode(void);

#ifdef __cplusplus
}
#endif
