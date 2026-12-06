@echo off
:: Eski SID spoof sonrasi reboot oncesi bir kez calistir (yönetici).
cd /d "%~dp0"
net session >nul 2>&1 || (
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)
echo MachineSid durumu...
C4.exe machinesid status
echo.
echo Senkronizasyon...
C4.exe machinesid sync
echo.
echo Kontrol...
C4.exe machinesid check
echo.
echo Bittiyse bir kez yeniden baslat.
pause