@echo off
:: Sadece C4.exe gerekir (mapper ve surucu icine gomulu). Yonetici olarak calistir.
cd /d "%~dp0"
net session >nul 2>&1 || (
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)
if not exist "C4.exe" (
    echo C4.exe bu klasorde olmali. Baska PCye sadece C4.exe (+ istege bagli bu .bat) kopyala.
    pause
    exit /b 1
)
echo Gomulu mapper testi (ayri kdmapper gerekmez)...
C4.exe probe-ci
if errorlevel 1 (
    echo HATA: ci.dll boot options. Guncel C4.exe kullan veya bize log gonder.
    pause
    exit /b 1
)
echo.
echo Apply basliyor...
C4.exe apply --yes --machine-guid --product-id --allow-system-volume
echo.
echo Cikis: %ERRORLEVEL%
pause