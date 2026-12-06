/* fixup.c - runs embedded fix.bat (Steam / ROB RUN / EAC uninstall). */
#include "fixup.h"
#include "resources.h"
#include "transport.h"
#include <stdio.h>
#include <wchar.h>

static int rs_fixup_write_resource(const wchar_t* path)
{
    HRSRC resource;
    HGLOBAL loaded;
    const void* data;
    DWORD size;
    HANDLE file;
    DWORD written = 0;
    BOOL ok;

    resource = FindResourceW(NULL, MAKEINTRESOURCEW(RS_RCDATA_FIX_BAT), RT_RCDATA);
    if (!resource)
        return 0;
    loaded = LoadResource(NULL, resource);
    data = loaded ? LockResource(loaded) : NULL;
    size = SizeofResource(NULL, resource);
    if (!data || !size)
        return 0;
    file = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return 0;
    ok = WriteFile(file, data, size, &written, NULL) && written == size &&
        FlushFileBuffers(file);
    CloseHandle(file);
    return ok != 0;
}

static DWORD rs_fixup_run_cmd(wchar_t* command)
{
    STARTUPINFOW startup;
    PROCESS_INFORMATION process;
    DWORD exit_code = 1;

    ZeroMemory(&startup, sizeof(startup));
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    ZeroMemory(&process, sizeof(process));
    if (!CreateProcessW(NULL, command, NULL, NULL, TRUE, CREATE_NO_WINDOW,
            NULL, NULL, &startup, &process))
        return (DWORD)-1;
    WaitForSingleObject(process.hProcess, INFINITE);
    GetExitCodeProcess(process.hProcess, &exit_code);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return exit_code;
}

static int rs_fixup_path_exists(const wchar_t* path)
{
    DWORD attrs = GetFileAttributesW(path);
    return attrs != INVALID_FILE_ATTRIBUTES;
}

static int rs_fixup_audit_leftovers(void)
{
    static const wchar_t* const kPaths[] = {
        L"C:\\Program Files (x86)\\Steam",
        L"C:\\Program Files\\Steam",
        L"C:\\Program Files (x86)\\EasyAntiCheat",
        L"C:\\Program Files (x86)\\EasyAntiCheat_EOS",
        L"C:\\ProgramData\\EasyAntiCheat",
        L"C:\\ProgramData\\EasyAntiCheat_EOS",
        L"C:\\Windows\\System32\\drivers\\EasyAntiCheat.sys",
        L"C:\\Windows\\System32\\drivers\\EasyAntiCheat_EOS.sys"
    };
    wchar_t expanded[MAX_PATH * 2];
    wchar_t profile[MAX_PATH];
    size_t index;
    int left = 0;

    wprintf(L"\n--- Post-fix verification ---\n");
    for (index = 0; index < _countof(kPaths); ++index) {
        if (rs_fixup_path_exists(kPaths[index])) {
            wprintf(L"  [LEFT] %ls\n", kPaths[index]);
            ++left;
        } else {
            wprintf(L"  [OK]   %ls\n", kPaths[index]);
        }
    }
    if (GetEnvironmentVariableW(L"USERPROFILE", profile, _countof(profile))) {
        _snwprintf_s(expanded, _countof(expanded), _TRUNCATE,
            L"%s\\AppData\\LocalLow\\Kefir\\ROB RUN", profile);
        if (rs_fixup_path_exists(expanded)) {
            wprintf(L"  [LEFT] %ls\n", expanded);
            ++left;
        } else {
            wprintf(L"  [OK]   %ls\n", expanded);
        }
    }
    wprintf(L"\n");
    if (left == 0)
        wprintf(L"RESULT: No standard install paths remain.\n");
    else
        wprintf(L"RESULT: %d path(s) still present - reboot and run GAME FIX again.\n", left);
    wprintf(L"Details: %%USERPROFILE%%\\Desktop\\fix-log.txt\n\n");
    return left;
}

int rs_fixup_run(void)
{
    wchar_t state[MAX_PATH * 2];
    wchar_t bat[MAX_PATH * 2];
    wchar_t command[2048];
    DWORD exit_code;

    if (!rs_state_directory(state, _countof(state))) {
        fwprintf(stderr, L"Could not resolve %%ProgramData%%\\FeloniousSpoofer.\n");
        return 1;
    }
    _snwprintf_s(bat, _countof(bat), _TRUNCATE, L"%s\\fix.bat", state);
    if (!rs_fixup_write_resource(bat)) {
        fwprintf(stderr, L"Could not extract embedded fix.bat.\n");
        return 1;
    }

    wprintf(L"============================================\n");
    wprintf(L" ROB RUN / STEAM / EAC CLEANUP (fix.bat)\n");
    wprintf(L"============================================\n");
    wprintf(L"Log file: %%USERPROFILE%%\\Desktop\\fix-log.txt\n\n");

    _snwprintf_s(command, _countof(command), _TRUNCATE,
        L"cmd.exe /d /s /c \"set HWID_ORCHESTRATED=1&& cd /d \"%s\"&& call fix.bat\"",
        state);
    exit_code = rs_fixup_run_cmd(command);
    if (exit_code == (DWORD)-1) {
        fwprintf(stderr, L"Could not start fix.bat (%lu).\n", GetLastError());
        return 1;
    }
    if (exit_code != 0)
        wprintf(L"fix.bat exited with code %lu.\n", exit_code);

    return rs_fixup_audit_leftovers();
}