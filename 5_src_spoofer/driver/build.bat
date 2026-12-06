@echo off
setlocal enabledelayedexpansion
rem Build only the standalone FeloniousSpoofer driver.  This does not load it.
cd /d "%~dp0"

set "WINSDK=%ProgramFiles(x86)%\Windows Kits\10"
set "SDK=10.0.26100.0"
if not exist "%WINSDK%\Include\%SDK%\km\ntddk.h" (
    for /f "delims=" %%D in ('dir /b /ad "%WINSDK%\Include\10.*" 2^>nul') do (
        if not exist "%WINSDK%\Include\%SDK%\km\ntddk.h" set "SDK=%%D"
    )
)

call "%~dp0..\scripts\find-vs.bat" || exit /b 1
if not exist "%VS%\VC\Tools\MSVC" (
    echo [ERROR] MSVC toolset not found under the selected Visual Studio install.
    exit /b 1
)

set "MSVC="
for /f "delims=" %%D in ('dir /b /ad "%VS%\VC\Tools\MSVC" 2^>nul') do set "MSVC=%%D"
if not defined MSVC (
    echo [ERROR] No MSVC toolset was found.
    exit /b 1
)
set "CLX=%VS%\VC\Tools\MSVC\%MSVC%\bin\Hostx64\x64\cl.exe"
set "LNKX=%VS%\VC\Tools\MSVC\%MSVC%\bin\Hostx64\x64\link.exe"
set "INC_KM=%WINSDK%\Include\%SDK%\km"
set "INC_SH=%WINSDK%\Include\%SDK%\shared"
set "INC_CRT=%WINSDK%\Include\%SDK%\km\crt"
set "LIB_KM=%WINSDK%\Lib\%SDK%\km\x64"

if not exist "%CLX%" echo [ERROR] cl.exe missing. & exit /b 1
if not exist "%INC_KM%\ntddk.h" (
    if exist "felonious.sys" (
        echo [SKIP] WDK not installed - using existing felonious.sys
        exit /b 0
    )
    echo [ERROR] WDK kernel headers missing. Install WDK or keep felonious.sys.
    exit /b 1
)
if not exist "x64\Release" mkdir "x64\Release"

set "CFLAGS=/c /nologo /W3 /O2 /D_WIN64 /D_AMD64_ /DAMD64 /DNDEBUG /MT /GS- /Zc:wchar_t /Zc:forScope /GR- /kernel"

echo [1/7] main.c
"%CLX%" %CFLAGS% /I"%INC_KM%" /I"%INC_SH%" /I"%INC_CRT%" /Fo"x64\Release\main.obj" main.c || goto fail
echo [2/7] disk.c
"%CLX%" %CFLAGS% /I"%INC_KM%" /I"%INC_SH%" /I"%INC_CRT%" /Fo"x64\Release\disk.obj" disk.c || goto fail
echo [3/7] smbios.c
"%CLX%" %CFLAGS% /I"%INC_KM%" /I"%INC_SH%" /I"%INC_CRT%" /Fo"x64\Release\smbios.obj" smbios.c || goto fail
echo [4/7] wmi.c
"%CLX%" %CFLAGS% /I"%INC_KM%" /I"%INC_SH%" /I"%INC_CRT%" /Fo"x64\Release\wmi.obj" wmi.c || goto fail
echo [5/7] firmware.c
"%CLX%" %CFLAGS% /I"%INC_KM%" /I"%INC_SH%" /I"%INC_CRT%" /Fo"x64\Release\firmware.obj" firmware.c || goto fail
echo [7/8] gpu.c
"%CLX%" %CFLAGS% /I"%INC_KM%" /I"%INC_SH%" /I"%INC_CRT%" /Fo"x64\Release\gpu.obj" gpu.c || goto fail
echo [8/8] nic.c
"%CLX%" %CFLAGS% /I"%INC_KM%" /I"%INC_SH%" /I"%INC_CRT%" /Fo"x64\Release\nic.obj" nic.c || goto fail

echo [6/7] link felonious.sys
"%LNKX%" /OUT:"x64\Release\felonious.sys" /MAP:"x64\Release\felonious.map" /NOLOGO ^
  /NODEFAULTLIB /LIBPATH:"%LIB_KM%" ntoskrnl.lib hal.lib wdmsec.lib BufferOverflowK.lib ^
  /SUBSYSTEM:NATIVE /DRIVER /ENTRY:DriverEntry /MACHINE:X64 /KERNEL ^
  "x64\Release\main.obj" "x64\Release\disk.obj" "x64\Release\smbios.obj" "x64\Release\wmi.obj" "x64\Release\firmware.obj" "x64\Release\nic.obj" "x64\Release\gpu.obj" || goto fail

copy /Y "x64\Release\felonious.sys" "felonious.sys" >nul || goto fail
echo BUILD_OK -^> driver\felonious.sys
exit /b 0

:fail
echo BUILD_FAIL
exit /b 1
