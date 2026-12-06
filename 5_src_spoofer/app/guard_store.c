#include "guard.h"
#include "guard_internal.h"
#include <stdio.h>
#include <wchar.h>

#pragma comment(lib, "crypt32.lib")

static int rs_guard_data_dir(wchar_t* out, size_t out_count)
{
    DWORD length = GetEnvironmentVariableW(L"ProgramData", out, (DWORD)out_count);
    if (!length || length >= out_count) {
        wcsncpy_s(out, out_count, L"C:\\ProgramData", _TRUNCATE);
    } else {
        out[length] = L'\0';
    }
    wcscat_s(out, out_count, L"\\FeloniousSpoofer");
    CreateDirectoryW(out, NULL);
    return 1;
}

static void rs_guard_join(const wchar_t* dir, const wchar_t* name,
    wchar_t* out, size_t out_count)
{
    _snwprintf_s(out, out_count, _TRUNCATE, L"%s\\%s", dir, name);
}

int rs_guard_config_api(wchar_t* out, size_t out_count)
{
    wchar_t dir[MAX_PATH * 2];
    wchar_t path[MAX_PATH * 3];
    wchar_t line[512];
    FILE* file;

    wcsncpy_s(out, out_count, C4_GUARD_DEFAULT_API, _TRUNCATE);
    rs_guard_data_dir(dir, _countof(dir));
    rs_guard_join(dir, L"guard.ini", path, _countof(path));
    file = _wfopen(path, L"r");
    if (!file)
        return 1;
    while (fgetws(line, _countof(line), file)) {
        wchar_t* key;
        wchar_t* value;
        if (wcsncmp(line, L"api_url=", 8) == 0) {
            key = line + 8;
            while (*key == L' ' || *key == L'\t')
                ++key;
            value = key;
            while (*value && *value != L'\r' && *value != L'\n')
                ++value;
            *value = L'\0';
            if (key[0])
                wcsncpy_s(out, out_count, key, _TRUNCATE);
            break;
        }
    }
    fclose(file);
    return 1;
}

int rs_guard_session_path(wchar_t* out, size_t out_count)
{
    wchar_t dir[MAX_PATH * 2];
    rs_guard_data_dir(dir, _countof(dir));
    rs_guard_join(dir, L"guard.lic", out, out_count);
    return 1;
}

int rs_guard_save_blob(const void* data, DWORD size)
{
    wchar_t path[MAX_PATH * 3];
    DATA_BLOB plain;
    DATA_BLOB cipher = { 0 };
    FILE* file;
    size_t written;

    if (!rs_guard_session_path(path, _countof(path)))
        return 0;
    plain.pbData = (BYTE*)data;
    plain.cbData = size;
    if (!CryptProtectData(&plain, L"C4 Guard", NULL, NULL, NULL, 0, &cipher))
        return 0;
    file = _wfopen(path, L"wb");
    if (!file) {
        LocalFree(cipher.pbData);
        return 0;
    }
    written = fwrite(cipher.pbData, 1, cipher.cbData, file);
    fclose(file);
    LocalFree(cipher.pbData);
    return written == cipher.cbData;
}

int rs_guard_load_blob(BYTE** data, DWORD* size)
{
    wchar_t path[MAX_PATH * 3];
    DATA_BLOB cipher = { 0 };
    DATA_BLOB plain = { 0 };
    FILE* file;
    long file_size;

    *data = NULL;
    *size = 0;
    if (!rs_guard_session_path(path, _countof(path)))
        return 0;
    file = _wfopen(path, L"rb");
    if (!file)
        return 0;
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return 0;
    }
    file_size = ftell(file);
    if (file_size <= 0 || file_size > 65536) {
        fclose(file);
        return 0;
    }
    rewind(file);
    cipher.pbData = (BYTE*)HeapAlloc(GetProcessHeap(), 0, (SIZE_T)file_size);
    if (!cipher.pbData) {
        fclose(file);
        return 0;
    }
    cipher.cbData = (DWORD)fread(cipher.pbData, 1, (size_t)file_size, file);
    fclose(file);
    if (cipher.cbData != (DWORD)file_size) {
        HeapFree(GetProcessHeap(), 0, cipher.pbData);
        return 0;
    }
    if (!CryptUnprotectData(&cipher, NULL, NULL, NULL, NULL, 0, &plain)) {
        HeapFree(GetProcessHeap(), 0, cipher.pbData);
        return 0;
    }
    HeapFree(GetProcessHeap(), 0, cipher.pbData);
    *data = plain.pbData;
    *size = plain.cbData;
    return 1;
}

/* Blob text lines: hwid= expires= token= key= */
int rs_guard_parse_session(const BYTE* data, DWORD size,
    wchar_t* hwid, size_t hwid_count,
    wchar_t* key, size_t key_count,
    wchar_t* token, size_t token_count,
    unsigned long long* expires)
{
    wchar_t buffer[4096];
    wchar_t* line;
    wchar_t* context = NULL;

    if (size >= sizeof(buffer) / sizeof(wchar_t))
        return 0;
    memcpy(buffer, data, size);
    buffer[size / sizeof(wchar_t)] = L'\0';

    hwid[0] = key[0] = token[0] = L'\0';
    *expires = 0;

    line = wcstok_s(buffer, L"\r\n", &context);
    while (line) {
        if (wcsncmp(line, L"hwid=", 5) == 0)
            wcsncpy_s(hwid, hwid_count, line + 5, _TRUNCATE);
        else if (wcsncmp(line, L"key=", 4) == 0)
            wcsncpy_s(key, key_count, line + 4, _TRUNCATE);
        else if (wcsncmp(line, L"token=", 6) == 0)
            wcsncpy_s(token, token_count, line + 6, _TRUNCATE);
        else if (wcsncmp(line, L"expires=", 8) == 0)
            *expires = _wcstoui64(line + 8, NULL, 10);
        line = wcstok_s(NULL, L"\r\n", &context);
    }
    return hwid[0] && key[0] && *expires > 0;
}

int rs_guard_write_session(const wchar_t* hwid, const wchar_t* key,
    const wchar_t* token, unsigned long long expires)
{
    wchar_t buffer[2048];
    size_t chars;

    _snwprintf_s(buffer, _countof(buffer), _TRUNCATE,
        L"hwid=%s\r\nkey=%s\r\ntoken=%s\r\nexpires=%llu\r\n",
        hwid, key, token ? token : L"", expires);
    chars = wcslen(buffer) * sizeof(wchar_t);
    return rs_guard_save_blob(buffer, (DWORD)chars);
}

int rs_guard_read_session(wchar_t* hwid, size_t hwid_count,
    wchar_t* key, size_t key_count,
    wchar_t* token, size_t token_count,
    unsigned long long* expires)
{
    BYTE* data = NULL;
    DWORD size = 0;
    int ok;

    if (!rs_guard_load_blob(&data, &size))
        return 0;
    ok = rs_guard_parse_session(data, size, hwid, hwid_count,
        key, key_count, token, token_count, expires);
    LocalFree(data);
    return ok;
}