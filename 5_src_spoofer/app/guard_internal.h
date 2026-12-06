#ifndef C4_GUARD_INTERNAL_H
#define C4_GUARD_INTERNAL_H

#include <windows.h>

int rs_guard_config_api(wchar_t* out, size_t out_count);
int rs_guard_save_blob(const void* data, DWORD size);
int rs_guard_load_blob(BYTE** data, DWORD* size);
int rs_guard_write_session(const wchar_t* hwid, const wchar_t* key,
    const wchar_t* token, unsigned long long expires);
int rs_guard_read_session(wchar_t* hwid, size_t hwid_count,
    wchar_t* key, size_t key_count,
    wchar_t* token, size_t token_count,
    unsigned long long* expires);

typedef struct RS_GUARD_VALIDATE_RESULT {
    int ok;
    unsigned long long expires;
    wchar_t message[512];
    wchar_t token[128];
} RS_GUARD_VALIDATE_RESULT;

int rs_guard_validate_online(const wchar_t* api_base,
    const wchar_t* license_key, const wchar_t* hwid,
    RS_GUARD_VALIDATE_RESULT* result);

#endif