/* acclean.c - EAC / Rob Run pre-flight checks and BYOVD cleanup.
 * Ported from spof AC_TEMIZLIK.bat and DURUM_KONTROL.bat (v1.3). */
#include "acclean.h"
#include "transport.h"
#include <stdio.h>
#include <tlhelp32.h>
#include <wchar.h>

static void rs_ac_run_hidden(wchar_t* command)
{
    STARTUPINFOW startup;
    PROCESS_INFORMATION process;

    ZeroMemory(&startup, sizeof(startup));
    startup.cb = sizeof(startup);
    ZeroMemory(&process, sizeof(process));
    if (!CreateProcessW(NULL, command, NULL, NULL, FALSE, CREATE_NO_WINDOW,
            NULL, NULL, &startup, &process))
        return;
    WaitForSingleObject(process.hProcess, 60000);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
}

static int rs_ac_service_present(const wchar_t* name)
{
    SC_HANDLE manager;
    SC_HANDLE service;
    int present = 0;

    manager = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (!manager)
        return 0;
    service = OpenServiceW(manager, name, SERVICE_QUERY_STATUS);
    if (service) {
        present = 1;
        CloseHandle(service);
    }
    CloseServiceHandle(manager);
    return present;
}

static void rs_ac_stop_delete_service(const wchar_t* name)
{
    SC_HANDLE manager;
    SC_HANDLE service;
    SERVICE_STATUS status;

    manager = OpenSCManagerW(NULL, NULL, SC_MANAGER_ALL_ACCESS);
    if (!manager)
        return;
    service = OpenServiceW(manager, name,
        SERVICE_STOP | DELETE | SERVICE_QUERY_STATUS);
    if (service) {
        ControlService(service, SERVICE_CONTROL_STOP, &status);
        DeleteService(service);
        CloseHandle(service);
    }
    CloseServiceHandle(manager);
}

static int rs_ac_process_running(const wchar_t* image)
{
    HANDLE snapshot;
    PROCESSENTRY32W entry;
    int found = 0;

    snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
        return 0;
    entry.dwSize = sizeof(entry);
    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (!_wcsicmp(entry.szExeFile, image)) {
                found = 1;
                break;
            }
        } while (Process32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return found;
}

static void rs_ac_kill(const wchar_t* image)
{
    wchar_t command[128];
    _snwprintf_s(command, _countof(command), _TRUNCATE,
        L"taskkill.exe /f /im %s", image);
    rs_ac_run_hidden(command);
}

static int rs_ac_audit_service(const wchar_t* name, int* issues)
{
    if (rs_ac_service_present(name)) {
        wprintf(L"  [RISK] %ls - driver installed\n", name);
        ++*issues;
        return 1;
    }
    wprintf(L"  [OK]   %ls - absent\n", name);
    return 0;
}

static int rs_ac_audit_process(const wchar_t* name, int* issues)
{
    if (rs_ac_process_running(name)) {
        wprintf(L"  [RISK] %ls - running\n", name);
        ++*issues;
        return 1;
    }
    wprintf(L"  [OK]   %ls - not running\n", name);
    return 0;
}

static void rs_ac_backup_razer_run(void)
{
    HKEY key;
    wchar_t value[MAX_PATH * 4];
    DWORD type;
    DWORD size;
    wchar_t state[MAX_PATH * 2];
    wchar_t path[MAX_PATH * 4];
    HANDLE file;
    DWORD written;

    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
            L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Run",
            0, KEY_READ, &key) != ERROR_SUCCESS)
        return;
    size = sizeof(value);
    if (RegQueryValueExW(key, L"RazerCortex", NULL, &type,
            (LPBYTE)value, &size) != ERROR_SUCCESS ||
        (type != REG_SZ && type != REG_EXPAND_SZ)) {
        RegCloseKey(key);
        return;
    }
    RegCloseKey(key);
    if (!rs_state_directory(state, _countof(state)))
        return;
    _snwprintf_s(path, _countof(path), _TRUNCATE, L"%s\\razer_run.txt", state);
    file = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return;
    {
        char narrow[MAX_PATH * 8];
        int bytes = WideCharToMultiByte(CP_UTF8, 0, value, -1,
            narrow, (int)sizeof(narrow), NULL, NULL);
        if (bytes > 1)
            WriteFile(file, narrow, (DWORD)(bytes - 1), &written, NULL);
    }
    CloseHandle(file);
    wprintf(L"      [i] Razer autostart backed up to %%ProgramData%%\\FeloniousSpoofer\\razer_run.txt\n");
}

static void rs_ac_remove_razer_autostart(void)
{
    HKEY key;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
            L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Run",
            0, KEY_SET_VALUE, &key) == ERROR_SUCCESS) {
        RegDeleteValueW(key, L"RazerCortex");
        RegCloseKey(key);
    }
}

static int rs_ac_audit_core(int* issues)
{
    static const wchar_t* const kServices[] = {
        L"cpuz165", L"cpuz162", L"uiomap", L"gdrv3", L"RTCore64",
        L"MSIO", L"WinDivert"
    };
    static const wchar_t* const kProcesses[] = {
        L"RazerCortex.exe", L"GCC.exe", L"goodbyedpi.exe", L"winws.exe"
    };
    size_t index;

    *issues = 0;
    wprintf(L"\n");
    for (index = 0; index < _countof(kServices); ++index)
        rs_ac_audit_service(kServices[index], issues);
    for (index = 0; index < _countof(kProcesses); ++index)
        rs_ac_audit_process(kProcesses[index], issues);
    return *issues;
}

static void rs_ac_print_result(int issues)
{
    wprintf(L"\n");
    if (issues == 0) {
        wprintf(L"RESULT: CLEAN - safe to launch the game.\n");
    } else {
        wprintf(L"RESULT: RISK - %d item(s) found.\n", issues);
        wprintf(L"Run AC CLEAN as administrator, or reboot and try again.\n");
    }
    wprintf(L"\n");
    wprintf(L"NOTE: ndisrd / WinpkFilter is intentionally left alone (may be required for networking).\n");
}

int rs_ac_audit(void)
{
    int issues;

    wprintf(L"============================================\n");
    wprintf(L" ANTI-CHEAT PRE-FLIGHT CHECK\n");
    wprintf(L"============================================\n");
    rs_ac_audit_core(&issues);
    rs_ac_print_result(issues);
    return issues;
}

int rs_ac_clean(void)
{
    static const wchar_t* const kDpiProcesses[] = {
        L"goodbyedpi.exe", L"winws.exe", L"byedpi.exe", L"dpitunnel.exe"
    };
    static const wchar_t* const kWinDivertServices[] = {
        L"WinDivert", L"WinDivert1.4", L"WinDivert1.3", L"winpcap"
    };
    static const wchar_t* const kVulnDrivers[] = {
        L"cpuz165", L"cpuz162", L"cpuz149", L"cpuz148", L"uiomap",
        L"gdrv3", L"gdrv2", L"iqvw64e", L"RTCore64", L"MSIO", L"MsIo64",
        L"msiocomm", L"NTIOLib_CC_COMM", L"NTIOLib_X64",
        L"CorsairLLAccess64", L"CorsairLLAccess", L"WinRing0",
        L"WinRing0x64", L"inpoutx64", L"inpout32", L"AsIO3", L"AsIO2",
        L"CtiIo64", L"EIO64", L"RobrunKernel", L"GENERICDRV",
        L"PhyMemMonitor", L"PMxDrv"
    };
    wchar_t command[256];
    size_t index;
    int issues;

    wprintf(L"============================================\n");
    wprintf(L" ANTI-CHEAT CONFLICT CLEANUP\n");
    wprintf(L"============================================\n");
    wprintf(L"\n");

    wprintf(L"[1/6] Closing Razer Cortex (cpuz165 source)...\n");
    rs_ac_backup_razer_run();
    rs_ac_kill(L"RazerCortex.exe");
    rs_ac_remove_razer_autostart();

    wprintf(L"[2/6] Closing Gigabyte Control Center...\n");
    rs_ac_kill(L"GCC.exe");
    _snwprintf_s(command, _countof(command), _TRUNCATE,
        L"schtasks.exe /change /tn GCC /disable");
    rs_ac_run_hidden(command);

    wprintf(L"[3/6] Closing DPI tools (WinDivert source)...\n");
    for (index = 0; index < _countof(kDpiProcesses); ++index)
        rs_ac_kill(kDpiProcesses[index]);

    wprintf(L"[4/6] Removing WinDivert drivers...\n");
    for (index = 0; index < _countof(kWinDivertServices); ++index)
        rs_ac_stop_delete_service(kWinDivertServices[index]);

    wprintf(L"[5/6] Removing vulnerable (BYOVD) drivers...\n");
    for (index = 0; index < _countof(kVulnDrivers); ++index)
        rs_ac_stop_delete_service(kVulnDrivers[index]);
    _snwprintf_s(command, _countof(command), _TRUNCATE,
        L"cmd.exe /c rmdir /s /q \"C:\\ProgramData\\CPUID Software\"");
    rs_ac_run_hidden(command);

    wprintf(L"[6/6] Verifying...\n");
    rs_ac_audit_core(&issues);
    rs_ac_print_result(issues);
    wprintf(L"Razer/GCC autostart backup: %%ProgramData%%\\FeloniousSpoofer\\razer_run.txt\n");
    return issues;
}