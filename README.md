# LVGL PC Simulator Base

一个面向 Windows 的 LVGL 9.6 PC 模拟器基座，用来在电脑上快速预览和调试嵌入式 UI。

基于 LVGL 官方 [lv_port_pc_vscode](https://github.com/lvgl/lv_port_pc_vscode)（SDL2）构建，额外提供了：

- ESP-IDF / FreeRTOS 最小兼容头，方便直接编译依赖 ESP32 的 UI 代码
- 文件持久化的 NVS 垫片（`sim_nvs.dat`）
- 键盘输入映射，支持短按返回、长按回主屏、游戏模式原始键值
- 通用页面导航栈，支持页面压栈、返回、回主屏
- `--page` / `--list-pages` / `--selftest` / `--screenshot` 命令行工具
- 截图批量导出脚本 `tools/capture.ps1`

仓库只包含模拟器基座和最小示例，不包含任何具体项目的业务页面或硬件驱动。

![home](docs/screenshot-home.png)

## 目录结构

```text
.
├─ build.ps1                 # 一键配置 + 编译
├─ demo/                     # 最小示例应用（主屏 / 计数器 / 关于）
├─ sim/
│  ├─ CMakeLists.txt
│  ├─ lv_conf.h              # LVGL 9.6 配置
│  ├─ include/               # ESP-IDF / FreeRTOS / SDL2 兼容头 + 基座接口
│  └─ src/
│     ├─ hal/                # 官方 SDL 显示/鼠标驱动
│     ├─ sim_main.c          # 入口、命令行、截图
│     ├─ sim_input.c         # 键盘映射
│     ├─ sim_nav.c           # 页面导航栈
│     ├─ sim_nvs.c           # NVS 文件持久化
│     ├─ sim_time.c          # 宿主机时间
│     └─ sim_esp.c           # ESP-IDF 日志 / 时间 / 堆接口垫片
├─ tools/
│  ├─ setup.ps1              # 下载 LVGL（非 submodule 方式时使用）
│  └─ capture.ps1            # 批量截图并转 PNG
└─ vendor/
   ├─ lvgl/                  # git submodule，LVGL v9.6.0
   └─ SDL2/SDL2-2.30.9/      # 已附带 VC 开发包
```

## 环境要求

- Windows 10/11
- Visual Studio 2019 或 2022，安装“使用 C++ 的桌面开发”
- CMake 3.12.4 及以上
- Git（用于拉取 LVGL 子模块）

SDL2 开发包已放在 `vendor/SDL2`，无需单独安装。

## 快速开始

```powershell
git clone --recursive https://github.com/terry65536/lvgl-pc-sim-base.git
cd lvgl-pc-sim-base
powershell -ExecutionPolicy Bypass -File .\build.ps1
.\build\sim.exe
```

如果克隆时没有加 `--recursive`：

```powershell
git submodule update --init --recursive
# 或者
powershell -ExecutionPolicy Bypass -File .\tools\setup.ps1
```

`build.ps1` 会自动从 PATH、CMake 安装目录、Visual Studio 和 ESP-IDF 工具目录中查找 CMake。也可以手动指定生成器或 CMake 路径：

```powershell
.\build.ps1 -Generator "Visual Studio 17 2022"
.\build.ps1 -CMake "C:\Program Files\CMake\bin\cmake.exe"
```

编译产物为 `build\sim.exe`，`SDL2.dll` 会自动复制到同目录。

## 命令行

```powershell
.\build\sim.exe                          # 交互运行
.\build\sim.exe --list-pages             # 列出可打开页面
.\build\sim.exe --page about             # 启动后直接打开关于页
.\build\sim.exe --selftest 80 --screenshot home.bmp
.\build\sim.exe --selftest 60 --page counter --screenshot counter.bmp
```

| 参数 | 说明 |
| --- | --- |
| `--selftest N` | 运行 N 帧后截图并退出 |
| `--screenshot PATH` | 截图输出路径，默认 `screenshot.bmp` |
| `--page NAME` | 启动后打开指定页面 |
| `--list-pages` | 打印页面名称后退出 |

批量截图：

```powershell
powershell -ExecutionPolicy Bypass -File .\tools\capture.ps1
# 输出 screenshots/home.png、counter.png、about.png
```

## 键盘映射

| 按键 | 功能 |
| --- | --- |
| ↑ / W | 焦点上移 |
| ↓ / S | 焦点下移 |
| Enter / Space / → / D | 确认 |
| Esc / ← / A / B | 返回（短按） |
| Esc / ← / A / B 长按 600ms | 回主屏 |
| N | KEY2 |

游戏模式下方向键只更新 `sim_input_raw()`，不再切换 LVGL 焦点。

## 接入自己的应用

1. 新建应用目录，实现 `sim/include/sim_app.h` 中的三个函数：

```c
void sim_app_init(lv_group_t *group);
lv_obj_t *sim_app_home_create(void);
const sim_page_t *sim_app_pages(int *count);
```

2. 用 `-AppDir` 指向应用目录重新编译：

```powershell
.\build.ps1 -AppDir "C:\path\to\your\ui"
```

3. 页面内部用基座工具做导航和输入：

```c
#include "sim_nav.h"
#include "sim_input.h"
#include "sim_time.h"

sim_nav_push(my_page_create);   // 打开子页面
sim_nav_back();                 // 返回
sim_nav_home();                 // 回主屏

uint32_t keys = sim_input_raw();
sim_input_set_game_mode(true);  // 游戏页接管方向键
```

4. NVS 直接使用 `nvs.h`，数据会保存到运行目录的 `sim_nvs.dat`：

```c
nvs_handle_t h;
nvs_open("myapp", NVS_READWRITE, &h);
nvs_set_u32(h, "count", 42);
nvs_commit(h);
nvs_close(h);
```

5. 应用依赖的硬件接口（GPIO、I2C、WiFi 等）在自己的源码里提供 PC 侧桩函数即可，编译时会自动链接。

## 限制

- 不模拟 ESP32 的 GPIO / I2C / SPI / ADC / WiFi / BLE / SD 卡等外设，需要应用自己补桩。
- NVS 是普通文件，不模拟 ESP 分区和磨损均衡。
- 时间直接取 Windows 本地时间，不模拟 SNTP 和时区设置。
- 显示固定为 240×320，可在 `sim/src/sim_main.c` 中修改。
- 截图依赖 32 位颜色缓冲（`LV_COLOR_DEPTH 32`）。

## 许可

本项目代码使用 MIT 许可，见 [LICENSE](LICENSE)。

LVGL、SDL2 和官方 PC 模拟器移植代码的许可见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。
