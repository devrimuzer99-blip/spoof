#include "guard.h"
#include "guard_internal.h"
#include "gui_lang.h"
#include <stdio.h>
#include <time.h>
#include <wchar.h>

static int rs_guard_hwid_matches(const wchar_t* stored)
{
    wchar_t current[128];
    if (!rs_guard_hwid(current, _countof(current)))
        return 0;
    return _wcsicmp(stored, current) == 0;
}

static int rs_guard_session_valid(void)
{
    wchar_t hwid[128];
    wchar_t key[128];
    wchar_t token[128];
    unsigned long long expires = 0;
    time_t now;

    if (!rs_guard_read_session(hwid, _countof(hwid), key, _countof(key),
            token, _countof(token), &expires)) {
        return 0;
    }
    if (!rs_guard_hwid_matches(hwid))
        return 0;
    now = time(NULL);
    if ((unsigned long long)now > expires)
        return 0;
    return 1;
}

static int rs_guard_try_online_refresh(void)
{
    wchar_t api[512];
    wchar_t hwid[128];
    wchar_t key[128];
    wchar_t token[128];
    unsigned long long expires = 0;
    RS_GUARD_VALIDATE_RESULT online;

    if (!rs_guard_read_session(hwid, _countof(hwid), key, _countof(key),
            token, _countof(token), &expires)) {
        return 0;
    }
    if (!rs_guard_hwid_matches(hwid))
        return 0;

    rs_guard_config_api(api, _countof(api));
    if (!rs_guard_validate_online(api, key, hwid, &online))
        return rs_guard_session_valid();
    if (!online.ok)
        return 0;
    rs_guard_write_session(hwid, key, online.token, online.expires);
    return 1;
}

int rs_guard_ensure(void)
{
#if C4_GUARD_DISABLED
    return 1;
#else
    if (rs_guard_session_valid())
        return 1;
    return rs_guard_try_online_refresh();
#endif
}