/* Offline probe for ci.dll boot-options discovery (Win10/Win11). */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

typedef struct {
    char name[9];
    uint32_t virtual_address;
    uint32_t virtual_size;
    uint32_t raw_pointer;
    uint32_t raw_size;
    uint32_t characteristics;
} SECTION;

static int read_file(const wchar_t* path, uint8_t** out, size_t* size)
{
    HANDLE file;
    LARGE_INTEGER li;
    DWORD read;
    uint8_t* data;

    *out = NULL;
    *size = 0;
    file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return 0;
    if (!GetFileSizeEx(file, &li) || li.QuadPart <= 0 || li.QuadPart > 0x6000000) {
        CloseHandle(file);
        return 0;
    }
    data = (uint8_t*)malloc((size_t)li.QuadPart);
    if (!data) {
        CloseHandle(file);
        return 0;
    }
    if (!ReadFile(file, data, (DWORD)li.QuadPart, &read, NULL) || read != (DWORD)li.QuadPart) {
        free(data);
        CloseHandle(file);
        return 0;
    }
    CloseHandle(file);
    *out = data;
    *size = read;
    return 1;
}

static int parse_sections(const uint8_t* image, size_t image_size, SECTION* sections, int max, int* count)
{
    uint32_t nt;
    uint16_t n, optional;
    size_t off;
    int i;

    if (image_size < 0x40)
        return 0;
    nt = *(const uint32_t*)(image + 0x3C);
    if (nt + 0x40 > image_size || memcmp(image + nt, "PE\0\0", 4) != 0)
        return 0;
    n = *(const uint16_t*)(image + nt + 6);
    optional = *(const uint16_t*)(image + nt + 20);
    off = nt + 24 + optional;
    if (n > max || off + (size_t)n * 40 > image_size)
        return 0;
    for (i = 0; i < n; ++i, off += 40) {
        memcpy(sections[i].name, image + off, 8);
        memcpy(&sections[i].virtual_size, image + off + 8, 4);
        memcpy(&sections[i].virtual_address, image + off + 12, 4);
        memcpy(&sections[i].raw_size, image + off + 16, 4);
        memcpy(&sections[i].raw_pointer, image + off + 20, 4);
        memcpy(&sections[i].characteristics, image + off + 36, 4);
    }
    *count = n;
    return 1;
}

static const SECTION* find_section(SECTION* s, int n, const char* name)
{
    int i;
    for (i = 0; i < n; ++i)
        if (_stricmp(s[i].name, name) == 0)
            return &s[i];
    return NULL;
}

static int offset_to_rva(SECTION* sections, int count, size_t offset, uint32_t* rva)
{
    int i;
    for (i = 0; i < count; ++i) {
        if (offset >= sections[i].raw_pointer &&
            offset < (size_t)sections[i].raw_pointer + sections[i].raw_size) {
            *rva = sections[i].virtual_address + (uint32_t)(offset - sections[i].raw_pointer);
            return 1;
        }
    }
    return 0;
}

static int is_rip_modrm(uint8_t v)
{
    static const uint8_t regs[] = { 0x05, 0x0D, 0x15, 0x1D, 0x25, 0x2D, 0x35, 0x3D };
    int i;
    for (i = 0; i < (int)(sizeof(regs) / sizeof(regs[0])); ++i)
        if (regs[i] == v)
            return 1;
    return 0;
}

static int rip_store(const uint8_t* code, size_t rem, size_t* len, int32_t* disp)
{
    if (rem >= 6 && code[0] == 0x89 && is_rip_modrm(code[1])) {
        *len = 6;
        *disp = *(const int32_t*)(code + 2);
        return 1;
    }
    if (rem >= 7 && code[0] == 0x44 && code[1] == 0x89 && is_rip_modrm(code[2])) {
        *len = 7;
        *disp = *(const int32_t*)(code + 3);
        return 1;
    }
    if (rem >= 7 && (code[0] == 0x48 || code[0] == 0x4C) && code[1] == 0x89 && is_rip_modrm(code[2])) {
        *len = 7;
        *disp = *(const int32_t*)(code + 3);
        return 1;
    }
    return 0;
}

static int in_policy(const SECTION* policy, uint32_t rva)
{
    uint32_t end = policy->virtual_address + policy->virtual_size;
    if (!policy->virtual_size)
        end = policy->virtual_address + policy->raw_size;
    return rva >= policy->virtual_address && rva + 4 <= end;
}

int main(void)
{
    wchar_t sys[MAX_PATH];
    wchar_t path[MAX_PATH];
    uint8_t* image = NULL;
    size_t size = 0;
    SECTION sections[64];
    int sc = 0;
    const SECTION* policy;
    uint32_t best = 0;
    int hits = 0;
    int i;

    GetSystemDirectoryW(sys, MAX_PATH);
    _snwprintf_s(path, _countof(path), _TRUNCATE, L"%s\\ci.dll", sys);
    if (!read_file(path, &image, &size)) {
        wprintf(L"read failed: %s\n", path);
        return 1;
    }
    if (!parse_sections(image, size, sections, 64, &sc)) {
        printf("parse failed\n");
        return 1;
    }
    policy = find_section(sections, sc, "CiPolicy");
    if (!policy)
        policy = find_section(sections, sc, "PAGEDATA");
    if (!policy)
        policy = find_section(sections, sc, "PAGE");
    printf("sections=%d policy=%s\n", sc, policy ? policy->name : "(missing)");
    for (i = 0; i < sc; ++i)
        printf("  [%s] va=%08x size=%x chars=%08x\n", sections[i].name,
            sections[i].virtual_address, sections[i].virtual_size, sections[i].characteristics);

    if (!policy) {
        free(image);
        return 1;
    }

    for (i = 0; i < sc; ++i) {
        size_t start, end, j;
        if (!(sections[i].characteristics & IMAGE_SCN_MEM_EXECUTE))
            continue;
        start = sections[i].raw_pointer;
        end = start + sections[i].raw_size;
        if (end > size)
            end = size;
        for (j = start; j + 6 < end; ++j) {
            size_t len = 0;
            int32_t disp = 0;
            uint32_t next = 0, target = 0;
            if (!rip_store(image + j, end - j, &len, &disp))
                continue;
            if (!offset_to_rva(sections, sc, j + len, &next))
                continue;
            target = next + (uint32_t)disp;
            if (!in_policy(policy, target))
                continue;
            ++hits;
            if (!best || target < best)
                best = target;
            if (hits <= 8)
                printf("hit rva=%08x at file+%zx\n", target, j);
        }
    }
    printf("total hits=%d best_rva=%08x\n", hits, best);

    {
        static const uint8_t kEnable[] = { 0x83, 0xC8, 0x06 };
        size_t k;
        for (k = 0; k + sizeof(kEnable) < size; ++k) {
            uint32_t here, next;
            int32_t disp;
            if (memcmp(image + k, kEnable, sizeof(kEnable)) != 0)
                continue;
            if (!offset_to_rva(sections, sc, k, &here))
                continue;
            if (k + 0x40 < size && image[k + 0x20] == 0x89 && image[k + 0x21] == 0x05) {
                disp = *(const int32_t*)(image + k + 0x22);
                if (offset_to_rva(sections, sc, k + 0x26, &next))
                    printf("enable store rva=%08x\n", next + (uint32_t)disp);
            }
        }
    }

    free(image);
    return best ? 0 : 2;
}