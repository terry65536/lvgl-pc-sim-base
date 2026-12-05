#pragma once

/* 仅用于 Windows/MSVC 的 POSIX 兼容垫片。
 * 应用源码使用 localtime_r / gmtime_r，MSVC 提供的是 *_s 版本。 */

#ifdef _MSC_VER
#include <time.h>
#include <string.h>

static __inline struct tm *sim_localtime_r(const time_t *t, struct tm *out)
{
    return localtime_s(out, t) == 0 ? out : NULL;
}

static __inline struct tm *sim_gmtime_r(const time_t *t, struct tm *out)
{
    return gmtime_s(out, t) == 0 ? out : NULL;
}

#define localtime_r(t, out) sim_localtime_r((t), (out))
#define gmtime_r(t, out)    sim_gmtime_r((t), (out))
#define strcasecmp          _stricmp
#define strncasecmp         _strnicmp
#endif
