@echo off
setlocal EnableDelayedExpansion
cd /d "%~dp0"

set "PATH=%ProgramFiles%\nodejs;%PATH%"

where node >nul 2>&1 || (
    echo [HATA] Node.js bulunamadi. https://nodejs.org/ kurup CMD'yi yeniden ac.
    exit /b 1
)

if not exist "node_modules\express\package.json" (
    echo [1/2] npm install...
    call npm install || exit /b 1
) else (
    echo [OK] node_modules mevcut.
)

if "%GUARD_ADMIN_TOKEN%"=="" (
    echo.
    echo GUARD_ADMIN_TOKEN tanimli degil.
    echo Ornek dogru kullanim:
    echo   set GUARD_ADMIN_TOKEN=uzun-gizli-metin-buraya
    echo   start.bat
    echo.
    set /p GUARD_ADMIN_TOKEN=Simdilik token gir ^(bos birakma^): 
    if "!GUARD_ADMIN_TOKEN!"=="" exit /b 1
)

echo [2/2] Sunucu basliyor: http://127.0.0.1:4789/admin/
node src\server.js
exit /b %ERRORLEVEL%