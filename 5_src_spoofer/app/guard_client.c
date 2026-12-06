#include "guard_internal.h"
#include <stdio.h>
#include <wchar.h>
#include <winhttp.h>

#pragma comment(lib, "winhttp.lib")

static void rs_guard_json_copy_string(const char* json, const char* key,
    wchar_t* out, size_t out_count)
{
    char pattern[64];
    const char* start;
    const char* end;
    char slice[768];
    size_t len;

    out[0] = L'\0';
    _snprintf_s(pattern, sizeof(pattern), _TRUNCATE, "\"%s\"", key);
    start = strstr(json, pattern);
    if (!start)
        return;
    start = strchr(start, ':');
    if (!start)
        return;
    ++start;
    while (*start == ' ' || *start == '\t')
        ++start;
    if (*start != '"') {
        if (strncmp(start, "true", 4) == 0 && key[0] == 'o' && key[1] == 'k')
            wcscpy_s(out, out_count, L"true");
        return;
    }
    ++start;
    end = start;
    while (*end && *end != '"')
        ++end;
    len = (size_t)(end - start);
    if (len >= sizeof(slice))
        len = sizeof(slice) - 1;
    memcpy(slice, start, len);
    slice[len] = '\0';
    MultiByteToWideChar(CP_UTF8, 0, slice, -1, out, (int)out_count);
}

static unsigned long long rs_guard_json_uint64(const char* json, const char* key)
{
    char pattern[64];
    const char* start;
    char digits[32];
    size_t index = 0;

    _snprintf_s(pattern, sizeof(pattern), _TRUNCATE, "\"%s\"", key);
    start = strstr(json, pattern);
    if (!start)
        return 0;
    start = strchr(start, ':');
    if (!start)
        return 0;
    ++start;
    while (*start == ' ' || *start == '\t')
        ++start;
    while (*start >= '0' && *start <= '9' && index + 1 < sizeof(digits)) {
        digits[index++] = *start++;
    }
    digits[index] = '\0';
  return digits[0] ? _strtoui64(digits, NULL, 10) : 0;
}

static int rs_guard_json_bool(const char* json, const char* key)
{
    char pattern[64];
    const char* start;

    _snprintf_s(pattern, sizeof(pattern), _TRUNCATE, "\"%s\"", key);
    start = strstr(json, pattern);
    if (!start)
        return 0;
    start = strchr(start, ':');
    if (!start)
        return 0;
    ++start;
    while (*start == ' ' || *start == '\t')
        ++start;
    return strncmp(start, "true", 4) == 0;
}

static int rs_guard_post_json(const wchar_t* url, const char* body,
    char* response, size_t response_cap)
{
    URL_COMPONENTS parts;
    wchar_t host[256];
    wchar_t path[512];
    wchar_t extra[2048];
    HINTERNET session = NULL;
    HINTERNET connection = NULL;
    HINTERNET request = NULL;
    DWORD flags = 0;
    DWORD read = 0;
    size_t total = 0;
    int ok = 0;

    response[0] = '\0';
    ZeroMemory(&parts, sizeof(parts));
    parts.dwStructSize = sizeof(parts);
    parts.lpszHostName = host;
    parts.dwHostNameLength = _countof(host);
    parts.lpszUrlPath = path;
    parts.dwUrlPathLength = _countof(path);
    parts.lpszExtraInfo = extra;
    parts.dwExtraInfoLength = _countof(extra);
    if (!WinHttpCrackUrl(url, 0, 0, &parts))
        return 0;

    session = WinHttpOpen(L"C4-Guard/1.0",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session)
        return 0;

    connection = WinHttpConnect(session, host, parts.nPort, 0);
    if (!connection)
        goto cleanup;
    flags = (parts.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
    request = WinHttpOpenRequest(connection, L"POST", path,
        NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    if (!request)
        goto cleanup;
    if (!WinHttpSendRequest(request,
            L"Content-Type: application/json\r\n", (DWORD)-1,
            (LPVOID)body, (DWORD)strlen(body), (DWORD)strlen(body), 0)) {
        goto cleanup;
    }
    if (!WinHttpReceiveResponse(request, NULL))
        goto cleanup;
    for (;;) {
        if (!WinHttpReadData(request, response + total,
                (DWORD)(response_cap - total - 1), &read))
            break;
        if (!read)
            break;
        total += read;
        if (total >= response_cap - 1)
            break;
    }
    response[total] = '\0';
    ok = total > 0;

cleanup:
    if (request) WinHttpCloseHandle(request);
    if (connection) WinHttpCloseHandle(connection);
    if (session) WinHttpCloseHandle(session);
    return ok;
}

int rs_guard_validate_online(const wchar_t* api_base,
    const wchar_t* license_key, const wchar_t* hwid,
    RS_GUARD_VALIDATE_RESULT* result)
{
    wchar_t url[1024];
    char body[1024];
    char response[8192];
    char key_utf8[256];
    char hwid_utf8[128];
    int body_len;

    ZeroMemory(result, sizeof(*result));
    {
        wchar_t base[512];
        size_t len;
        wcsncpy_s(base, _countof(base), api_base, _TRUNCATE);
        len = wcslen(base);
        while (len > 0 && base[len - 1] == L'/')
            base[--len] = L'\0';
        _snwprintf_s(url, _countof(url), _TRUNCATE, L"%s/api/v1/validate", base);
    }
    WideCharToMultiByte(CP_UTF8, 0, license_key, -1, key_utf8, sizeof(key_utf8), NULL, NULL);
    WideCharToMultiByte(CP_UTF8, 0, hwid, -1, hwid_utf8, sizeof(hwid_utf8), NULL, NULL);
    body_len = _snprintf_s(body, sizeof(body), _TRUNCATE,
        "{\"key\":\"%s\",\"hwid\":\"%s\",\"product\":\"c4\",\"version\":\"1\"}",
        key_utf8, hwid_utf8);

    if (body_len <= 0 || !rs_guard_post_json(url, body, response, sizeof(response)))
        return 0;

    result->ok = rs_guard_json_bool(response, "ok");
    result->expires = rs_guard_json_uint64(response, "expires_at");
    rs_guard_json_copy_string(response, "message", result->message, _countof(result->message));
    rs_guard_json_copy_string(response, "token", result->token, _countof(result->token));
    return 1;
}