#include "guard.h"
#include <bcrypt.h>
#include <stdio.h>
#include <wchar.h>

#pragma comment(lib, "bcrypt.lib")

static int rs_guard_read_reg_sz(HKEY root, const wchar_t* subkey,
    const wchar_t* value, wchar_t* out, DWORD out_chars)
{
    HKEY key = NULL;
    DWORD type = 0;
    DWORD size = out_chars * sizeof(wchar_t);
    LONG status;

    out[0] = L'\0';
    status = RegOpenKeyExW(root, subkey, 0, KEY_READ | KEY_WOW64_64KEY, &key);
    if (status != ERROR_SUCCESS)
        return 0;
    status = RegQueryValueExW(key, value, NULL, &type, (LPBYTE)out, &size);
    RegCloseKey(key);
    return status == ERROR_SUCCESS && type == REG_SZ && out[0];
}

static int rs_guard_system_drive_serial(wchar_t* out, size_t out_count)
{
    wchar_t root[MAX_PATH];
    DWORD serial = 0;

    if (GetWindowsDirectoryW(root, _countof(root)) < 2)
        return 0;
    root[3] = L'\0';
    if (!GetVolumeInformationW(root, NULL, 0, &serial, NULL, NULL, NULL, 0))
        return 0;
    _snwprintf_s(out, out_count, _TRUNCATE, L"%08lX", serial);
    return 1;
}

static int rs_guard_sha256_hex(const unsigned char* data, size_t size,
    wchar_t* out, size_t out_count)
{
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    UCHAR digest[32];
    NTSTATUS status;
    ULONG object_len = 0;
    ULONG result_len = 0;
    PUCHAR object = NULL;
    size_t index;

    if (out_count < 65)
        return 0;

    status = BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, NULL, 0);
    if (status < 0)
        return 0;
    status = BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH,
        (PUCHAR)&object_len, sizeof(object_len), &result_len, 0);
    if (status < 0) {
        BCryptCloseAlgorithmProvider(alg, 0);
        return 0;
    }
    object = (PUCHAR)HeapAlloc(GetProcessHeap(), 0, object_len);
    if (!object) {
        BCryptCloseAlgorithmProvider(alg, 0);
        return 0;
    }
    status = BCryptCreateHash(alg, &hash, object, object_len, NULL, 0, 0);
    if (status < 0)
        goto cleanup;
    status = BCryptHashData(hash, (PUCHAR)data, (ULONG)size, 0);
    if (status < 0)
        goto cleanup;
    status = BCryptFinishHash(hash, digest, sizeof(digest), 0);
    if (status < 0)
        goto cleanup;
    for (index = 0; index < sizeof(digest); ++index)
        _snwprintf_s(out + index * 2, 3, _TRUNCATE, L"%02X", digest[index]);
    out[64] = L'\0';

cleanup:
    if (hash)
        BCryptDestroyHash(hash);
    HeapFree(GetProcessHeap(), 0, object);
    BCryptCloseAlgorithmProvider(alg, 0);
    return status >= 0;
}

int rs_guard_hwid(wchar_t* out, size_t out_count)
{
    wchar_t machine_guid[128];
    wchar_t product_id[128];
    wchar_t serial[32];
    char payload[512];
    size_t used = 0;

    if (out_count < 65)
        return 0;

    machine_guid[0] = L'\0';
    product_id[0] = L'\0';
    serial[0] = L'\0';

    rs_guard_read_reg_sz(HKEY_LOCAL_MACHINE,
        L"SOFTWARE\\Microsoft\\Cryptography", L"MachineGuid",
        machine_guid, _countof(machine_guid));
    rs_guard_read_reg_sz(HKEY_LOCAL_MACHINE,
        L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
        L"ProductId", product_id, _countof(product_id));
    rs_guard_system_drive_serial(serial, _countof(serial));

    used = (size_t)snprintf(payload, sizeof(payload), "C4|MG:%ls|PID:%ls|VOL:%ls",
        machine_guid, product_id, serial);
    if (used == 0 || used >= sizeof(payload))
        return 0;
    return rs_guard_sha256_hex((const unsigned char*)payload, used, out, out_count);
}