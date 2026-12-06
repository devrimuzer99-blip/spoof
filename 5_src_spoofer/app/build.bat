@echo off
setlocal
cd /d "%~dp0"
call "%~dp0..\scripts\find-vs.bat" || exit /b 1
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1

if not exist "..\mapper\build\kdmapper.exe" echo [ERROR] Build the standalone mapper first. & exit /b 1
if not exist "..\driver\felonious.sys" echo [ERROR] Build the standalone driver first. & exit /b 1
if not exist "build" mkdir "build"
if not exist "..\dist" mkdir "..\dist"

set "CFLAGS=/nologo /O2 /W3 /MT /DUNICODE /D_UNICODE /D_CRT_SECURE_NO_WARNINGS /I.. /I..\shared"
echo [1/17] resources
rc /nologo /fo build\app.res app.rc || goto fail
echo [2/17] main.c
cl %CFLAGS% /c main.c /Fo:build\main.obj || goto fail
echo [3/17] state.c
cl %CFLAGS% /c state.c /Fo:build\state.obj || goto fail
echo [4/17] bios.c
cl %CFLAGS% /c bios.c /Fo:build\bios.obj || goto fail
echo [5/17] transport.c
cl %CFLAGS% /c transport.c /Fo:build\transport.obj || goto fail
echo [6/17] volume.c
cl %CFLAGS% /c volume.c /Fo:build\volume.obj || goto fail
echo [7/17] nic.c
cl %CFLAGS% /c nic.c /Fo:build\nic.obj || goto fail
echo [8/17] nicfilt.c
cl %CFLAGS% /c nicfilt.c /Fo:build\nicfilt.obj || goto fail
echo [9/17] gpu.c
cl %CFLAGS% /c gpu.c /Fo:build\gpu.obj || goto fail
echo [10/17] monitor.c
cl %CFLAGS% /c monitor.c /Fo:build\monitor.obj || goto fail
echo [11/17] winid.c
cl %CFLAGS% /c winid.c /Fo:build\winid.obj || goto fail
echo [12/17] gui.c
cl %CFLAGS% /c gui.c /Fo:build\gui.obj || goto fail
echo [13/17] acclean.c
cl %CFLAGS% /c acclean.c /Fo:build\acclean.obj || goto fail
echo [14/17] fixup.c
cl %CFLAGS% /c fixup.c /Fo:build\fixup.obj || goto fail
echo [15/17] gui_lang.c
cl %CFLAGS% /c gui_lang.c /Fo:build\gui_lang.obj || goto fail
echo [16/20] machinesid.c
cl %CFLAGS% /c machinesid.c /Fo:build\machinesid.obj || goto fail
echo [17/20] guard.c
cl %CFLAGS% /c guard.c /Fo:build\guard.obj || goto fail
echo [18/20] guard_hwid.c
cl %CFLAGS% /c guard_hwid.c /Fo:build\guard_hwid.obj || goto fail
echo [19/20] guard_store.c
cl %CFLAGS% /c guard_store.c /Fo:build\guard_store.obj || goto fail
echo [20/20] guard_client.c + guard_ui.c
cl %CFLAGS% /c guard_client.c /Fo:build\guard_client.obj || goto fail
cl %CFLAGS% /c guard_ui.c /Fo:build\guard_ui.obj || goto fail
echo [link] C4.exe
link /nologo /SUBSYSTEM:CONSOLE /MACHINE:X64 /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA /INCREMENTAL:NO ^
  /OUT:build\C4.exe /MANIFEST:EMBED /MANIFESTINPUT:app.manifest ^
  /MANIFESTUAC:"level='requireAdministrator' uiAccess='false'" ^
  build\main.obj build\state.obj build\bios.obj build\transport.obj build\volume.obj build\nic.obj build\nicfilt.obj build\gpu.obj build\monitor.obj build\winid.obj build\machinesid.obj build\gui.obj build\gui_lang.obj build\acclean.obj build\fixup.obj build\guard.obj build\guard_hwid.obj build\guard_store.obj build\guard_client.obj build\guard_ui.obj build\app.res ^
  advapi32.lib bcrypt.lib crypt32.lib winhttp.lib user32.lib gdi32.lib comctl32.lib uxtheme.lib dwmapi.lib shell32.lib msimg32.lib setupapi.lib iphlpapi.lib uuid.lib || goto fail
copy /Y build\C4.exe ..\dist\C4.exe >nul 2>&1
if errorlevel 1 (
    copy /Y build\C4.exe ..\dist\C4_yeni.exe >nul || goto fail
    echo BUILD_OK -^> dist\C4_yeni.exe ^(C4.exe acik - once kapatin^)
    exit /b 0
)
if exist "..\dist\FeloniousSpoofer.exe" del /f /q "..\dist\FeloniousSpoofer.exe" >nul 2>&1
if exist "..\mapper\build\kdmapper.exe" copy /Y "..\mapper\build\kdmapper.exe" "..\dist\kdmapper.exe" >nul 2>&1
echo BUILD_OK -^> dist\C4.exe
exit /b 0
:fail
echo BUILD_FAIL
exit /b 1
