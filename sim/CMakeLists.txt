cmake_minimum_required(VERSION 3.12.4)
project(lvgl_pc_sim_base C CXX)

# LVGL 9.6.x 源码目录。默认使用 git submodule。
set(LVGL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../vendor/lvgl"
    CACHE PATH "Path to the LVGL source tree")

# 仓库内附带的 SDL2 2.30.9 VC 开发包。
set(SDL2_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../vendor/SDL2/SDL2-2.30.9/cmake"
    CACHE PATH "Path to SDL2 CMake config")

# 应用源码目录。替换成自己的 UI 代码时传入 -DSIM_APP_DIR=...
set(SIM_APP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../demo"
    CACHE PATH "Directory containing the LVGL application sources")

if(NOT EXISTS "${LVGL_DIR}/lvgl.h")
    message(FATAL_ERROR
        "LVGL not found at '${LVGL_DIR}'.\n"
        "Run 'git submodule update --init --recursive' or tools/setup.ps1, "
        "or configure with -DLVGL_DIR=<path-to-lvgl>.")
endif()

if(NOT EXISTS "${SDL2_DIR}/sdl2-config.cmake")
    message(FATAL_ERROR
        "SDL2 CMake config not found at '${SDL2_DIR}'. "
        "The bundled package should contain vendor/SDL2/SDL2-2.30.9.")
endif()

if(NOT EXISTS "${SIM_APP_DIR}")
    message(FATAL_ERROR "SIM_APP_DIR '${SIM_APP_DIR}' does not exist")
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
foreach(cfg DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${cfg} ${CMAKE_BINARY_DIR})
endforeach()

if(MSVC)
    # MSVC 需要 /std:c11 才支持指定初始化器；/utf-8 保证中文源码正确解码。
    add_compile_options(
        "$<$<COMPILE_LANGUAGE:C>:/std:c11>"
        "$<$<COMPILE_LANGUAGE:CXX>:/std:c++17>"
        /Zc:preprocessor
        /utf-8
    )
endif()

# 必须在 add_subdirectory 之前 find_package，LVGL 的 SDL 依赖会复用这个 target。
find_package(SDL2 REQUIRED)

set(LV_BUILD_CONF_DIR ${CMAKE_CURRENT_SOURCE_DIR} CACHE PATH "Directory containing lv_conf.h")
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG OFF CACHE BOOL "" FORCE)

add_subdirectory(${LVGL_DIR} ${CMAKE_BINARY_DIR}/lvgl)

file(GLOB SIM_APP_SOURCES CONFIGURE_DEPENDS "${SIM_APP_DIR}/*.c")
if(NOT SIM_APP_SOURCES)
    message(FATAL_ERROR "No .c files found in SIM_APP_DIR '${SIM_APP_DIR}'")
endif()

# 模拟器基座：SDL 显示/鼠标、入口、键盘、NVS、时间、导航和 ESP 垫片。
set(SIM_SOURCES
    src/mouse_cursor_icon.c
    src/hal/hal.c
    src/sim_main.c
    src/sim_input.c
    src/sim_nav.c
    src/sim_nvs.c
    src/sim_esp.c
    src/sim_time.c
)

add_executable(sim ${SIM_SOURCES} ${SIM_APP_SOURCES})

get_filename_component(SIM_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include" ABSOLUTE)
get_filename_component(SIM_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src" ABSOLUTE)

# LVGL 的 SDL 驱动使用 <SDL2/SDL.h>，由 include/SDL2/SDL.h 转发；
# 这里把 SDL2 头路径也传给 lvgl 目标。
target_include_directories(lvgl PUBLIC ${SIM_INCLUDE_DIR} ${SDL2_INCLUDE_DIRS})

target_include_directories(sim PRIVATE
    ${SIM_INCLUDE_DIR}
    ${SIM_SRC_DIR}
    ${SIM_APP_DIR}
    ${SDL2_INCLUDE_DIRS}
    ${LVGL_DIR}
    ${LVGL_DIR}/include
)

target_compile_definitions(sim PRIVATE
    LV_CONF_INCLUDE_SIMPLE
    _CRT_SECURE_NO_WARNINGS
)

if(MSVC)
    target_compile_options(sim PRIVATE "/FI${SIM_INCLUDE_DIR}/sim_compat.h")
endif()

target_link_libraries(sim PRIVATE lvgl ${SDL2_LIBRARIES})

# 把 SDL2.dll 复制到 exe 旁，运行不再依赖 PATH。
if(SDL2_BINDIR)
    add_custom_command(TARGET sim POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${SDL2_BINDIR}/SDL2.dll"
                "$<TARGET_FILE_DIR:sim>/SDL2.dll"
        COMMENT "Copying SDL2.dll next to sim.exe"
    )
endif()

set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT sim)
