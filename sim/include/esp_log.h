#pragma once

void sim_log_write(const char *level, const char *tag, const char *fmt, ...);

#define ESP_LOGE(tag, ...) sim_log_write("E", tag, __VA_ARGS__)
#define ESP_LOGW(tag, ...) sim_log_write("W", tag, __VA_ARGS__)
#define ESP_LOGI(tag, ...) sim_log_write("I", tag, __VA_ARGS__)
#define ESP_LOGD(tag, ...) sim_log_write("D", tag, __VA_ARGS__)
#define ESP_LOGV(tag, ...) sim_log_write("V", tag, __VA_ARGS__)

#define ESP_LOG_LEVEL_LOCAL(level, tag, ...) sim_log_write(level, tag, __VA_ARGS__)
#define ESP_LOG_LEVEL(level, tag, ...) sim_log_write(level, tag, __VA_ARGS__)

static __inline void esp_log_level_set(const char *tag, int level)
{
    (void)tag;
    (void)level;
}

#define ESP_LOG_NONE    0
#define ESP_LOG_ERROR   1
#define ESP_LOG_WARN    2
#define ESP_LOG_INFO    3
#define ESP_LOG_DEBUG   4
#define ESP_LOG_VERBOSE 5
