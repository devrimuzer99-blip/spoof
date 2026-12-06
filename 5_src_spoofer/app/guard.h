#ifndef C4_GUARD_H
#define C4_GUARD_H

#include <windows.h>

/* Set to 0 when the license server + key gate should be enforced again. */
#ifndef C4_GUARD_DISABLED
#define C4_GUARD_DISABLED 1
#endif

/* Default license API (override in %%ProgramData%%\\FeloniousSpoofer\\guard.ini). */
#ifndef C4_GUARD_DEFAULT_API
#define C4_GUARD_DEFAULT_API L"http://127.0.0.1:4789"
#endif

/* Stable hardware fingerprint (SHA-256 hex, uppercase). */
int rs_guard_hwid(wchar_t* out, size_t out_count);

/* Console / CLI: cached session or stderr message. */
int rs_guard_ensure(void);

/* GUI: activation dialog; returns 0 if user must exit. */
int rs_guard_ensure_ui(HINSTANCE instance);

#endif