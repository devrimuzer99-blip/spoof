@echo off
:: Gomulu mapper testi - baska bilgisayarda sadece C4.exe yeterli.
cd /d "%~dp0"
net session >nul 2>&1 || (
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)
if not exist "C4.exe" (
    echo C4.exe bulunamadi.
    pause
    exit /b 1
)
echo.
C4.exe probe-ci
echo.
if errorlevel 1 (
    echo Basarisiz - cikis kodu %ERRORLEVEL%
) else (
    echo Tamam - boot options bulundu, apply mapper kullanabilir.
)
pause