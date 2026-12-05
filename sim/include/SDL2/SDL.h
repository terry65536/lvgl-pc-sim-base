#pragma once

/* SDL2 VC 开发包把头文件直接放在 include/ 下，而 LVGL 的 SDL 驱动使用
 * <SDL2/SDL.h>。这里做一个转发头，把 SDL2 包含路径统一起来。 */
#include <SDL.h>
