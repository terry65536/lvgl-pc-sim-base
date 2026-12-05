#include "sim_time.h"

#include <stdio.h>
#include <time.h>

static bool get_local(struct tm *out)
{
    time_t now = time(NULL);
#ifdef _MSC_VER
    return localtime_s(out, &now) == 0;
#else
    return localtime_r(&now, out) != NULL;
#endif
}

bool sim_time_valid(void)
{
    struct tm tm;
    return get_local(&tm);
}

void sim_time_clock_str(char *out, size_t n, bool with_seconds)
{
    struct tm tm;
    if (!out || !n) return;
    if (!get_local(&tm)) {
        snprintf(out, n, with_seconds ? "--:--:--" : "--:--");
        return;
    }
    if (with_seconds) {
        snprintf(out, n, "%02d:%02d:%02d", tm.tm_hour, tm.tm_min, tm.tm_sec);
    } else {
        snprintf(out, n, "%02d:%02d", tm.tm_hour, tm.tm_min);
    }
}

void sim_time_date_str(char *out, size_t n)
{
    struct tm tm;
    if (!out || !n) return;
    if (!get_local(&tm)) {
        snprintf(out, n, "---- -- --");
        return;
    }
    snprintf(out, n, "%04d-%02d-%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
}

void sim_time_datetime_str(char *out, size_t n)
{
    struct tm tm;
    if (!out || !n) return;
    if (!get_local(&tm)) {
        snprintf(out, n, "---- -- -- --:--:--");
        return;
    }
    snprintf(out, n, "%04d-%02d-%02d %02d:%02d:%02d",
             tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
             tm.tm_hour, tm.tm_min, tm.tm_sec);
}
