#pragma once

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 模拟器直接使用宿主机本地时间。 */
bool sim_time_valid(void);

/* 格式：HH:MM 或 HH:MM:SS */
void sim_time_clock_str(char *out, size_t n, bool with_seconds);

/* 格式：YYYY-MM-DD */
void sim_time_date_str(char *out, size_t n);

/* 格式：YYYY-MM-DD HH:MM:SS */
void sim_time_datetime_str(char *out, size_t n);

#ifdef __cplusplus
}
#endif
