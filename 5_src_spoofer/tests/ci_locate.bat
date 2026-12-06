@echo off
cd /d "%~dp0"
call ..\scripts\find-vs.bat || exit /b 1
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cl /nologo /W3 /O2 /MT /D_CRT_SECURE_NO_WARNINGS ci_locate.c /Fe:%TEMP%\ci_locate_probe.exe || exit /b 1
%TEMP%\ci_locate_probe.exe
exit /b %errorlevel%