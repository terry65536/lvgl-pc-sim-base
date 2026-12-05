#include "sim_app.h"
#include "sim_nav.h"
#include "sim_time.h"

#include "esp_app_desc.h"
#include "lvgl.h"
#include "nvs.h"

#include <stdio.h>

/* 最小示例：主屏、NVS 计数器、关于页。
 * 只使用公开的 LVGL API 和模拟器基座接口，方便替换成自己的应用。 */

static lv_obj_t *counter_create(void);
static lv_obj_t *about_create(void);

#define DEMO_NS       "demo"
#define DEMO_KEY_CNT  "count"

static lv_obj_t *make_screen(void)
{
    lv_obj_t *s = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(s, lv_color_hex(0xf5f7fb), 0);
    lv_obj_set_style_pad_all(s, 14, 0);
    lv_obj_set_style_pad_row(s, 10, 0);
    lv_obj_set_flex_flow(s, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(s, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_scrollbar_mode(s, LV_SCROLLBAR_MODE_OFF);
    return s;
}

static lv_obj_t *add_title(lv_obj_t *parent, const char *text)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(0x0f172a), 0);
    return label;
}

static lv_obj_t *add_hint(lv_obj_t *parent, const char *text)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_width(label, LV_PCT(100));
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(0x64748b), 0);
    return label;
}

static lv_obj_t *add_button(lv_obj_t *parent, const char *text,
                            lv_event_cb_t cb, void *user_data)
{
    lv_obj_t *btn = lv_button_create(parent);
    lv_obj_set_width(btn, LV_PCT(100));
    lv_obj_set_height(btn, 44);
    lv_obj_set_style_radius(btn, 8, 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x2563eb), 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x1d4ed8), LV_STATE_PRESSED);

    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, lv_color_hex(0xffffff), 0);
    lv_obj_center(label);

    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, user_data);
    return btn;
}

/* ---------------- NVS ---------------- */

static uint32_t counter_load(void)
{
    nvs_handle_t h;
    uint32_t value = 0;
    if (nvs_open(DEMO_NS, NVS_READONLY, &h) == ESP_OK) {
        nvs_get_u32(h, DEMO_KEY_CNT, &value);
        nvs_close(h);
    }
    return value;
}

static void counter_save(uint32_t value)
{
    nvs_handle_t h;
    if (nvs_open(DEMO_NS, NVS_READWRITE, &h) == ESP_OK) {
        nvs_set_u32(h, DEMO_KEY_CNT, value);
        nvs_commit(h);
        nvs_close(h);
    }
}

/* ---------------- 主屏 ---------------- */

static void open_counter_cb(lv_event_t *e)
{
    (void)e;
    sim_nav_push(counter_create);
}

static void open_about_cb(lv_event_t *e)
{
    (void)e;
    sim_nav_push(about_create);
}

lv_obj_t *sim_app_home_create(void)
{
    lv_obj_t *s = make_screen();

    add_title(s, "LVGL PC Sim");
    add_hint(s, "Reusable SDL2 simulator base");

    lv_obj_t *counter = add_button(s, "Counter", open_counter_cb, NULL);
    add_button(s, "About", open_about_cb, NULL);
    add_hint(s, "Up/Down: focus\nEnter: open   Esc: back\nEsc long: home");

    lv_group_focus_obj(counter);
    return s;
}

/* ---------------- 计数器 ---------------- */

static lv_obj_t *s_counter_label = NULL;
static uint32_t s_counter_value = 0;

static void counter_inc_cb(lv_event_t *e)
{
    (void)e;
    s_counter_value++;
    counter_save(s_counter_value);
    lv_label_set_text_fmt(s_counter_label, "%u", (unsigned)s_counter_value);
}

static lv_obj_t *counter_create(void)
{
    lv_obj_t *s = make_screen();
    add_title(s, "Counter");
    add_hint(s, "Value persists in sim_nvs.dat");

    s_counter_value = counter_load();
    s_counter_label = lv_label_create(s);
    lv_label_set_text_fmt(s_counter_label, "%u", (unsigned)s_counter_value);
    lv_obj_set_style_text_font(s_counter_label, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(s_counter_label, lv_color_hex(0x1d4ed8), 0);

    lv_obj_t *btn = add_button(s, "Press Enter +1", counter_inc_cb, NULL);
    add_hint(s, "Esc: back   Esc long: home");

    lv_group_focus_obj(btn);
    return s;
}

/* ---------------- 关于 ---------------- */

static lv_obj_t *about_create(void)
{
    lv_obj_t *s = make_screen();
    add_title(s, "About");

    const esp_app_desc_t *desc = esp_app_get_description();
    char now[32];
    sim_time_datetime_str(now, sizeof(now));

    char text[256];
    snprintf(text, sizeof(text),
             "LVGL PC Simulator Base\n"
             "LVGL %d.%d.%d\n"
             "Build: %s %s\n"
             "Display: 240 x 320\n"
             "Host time: %s",
             LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR, LVGL_VERSION_PATCH,
             desc->date, desc->time, now);

    lv_obj_t *label = lv_label_create(s);
    lv_label_set_text(label, text);
    lv_obj_set_width(label, LV_PCT(100));
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_style_text_color(label, lv_color_hex(0x334155), 0);

    add_hint(s, "Esc: back   Esc long: home");
    return s;
}

/* ---------------- 注册 ---------------- */

static const sim_page_t PAGES[] = {
    { "counter", "Counter", counter_create },
    { "about",   "About",   about_create   },
};

void sim_app_init(lv_group_t *group)
{
    (void)group;
}

const sim_page_t *sim_app_pages(int *count)
{
    if (count) *count = (int)(sizeof(PAGES) / sizeof(PAGES[0]));
    return PAGES;
}
