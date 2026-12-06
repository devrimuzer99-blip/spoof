@echo off
chcp 65001 >nul
setlocal enabledelayedexpansion
title AC TEMIZLIK - Rob Run  (v1.3)

net session >nul 2>&1
if %errorlevel% neq 0 (
  echo Yonetici izni isteniyor...
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)

cd /d "%~dp0"
set SORUN=0

echo ============================================
echo  ROB RUN - ANTI-CHEAT CAKISMA TEMIZLIGI
echo ============================================
echo.

echo [1/6] Razer Cortex kapatiliyor (cpuz165 surucusunun kaynagi)...
powershell -NoProfile -Command "$k='HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Run'; $v=(Get-ItemProperty -LiteralPath $k -Name RazerCortex -ErrorAction SilentlyContinue).RazerCortex; if($v){ New-Item -ItemType Directory -Force -Path '%~dp0yedek' | Out-Null; Set-Content -LiteralPath '%~dp0yedek\razer_run.txt' -Value $v -Encoding UTF8; Write-Host '      [i] Autostart degeri yedeklendi (yedek\razer_run.txt)' }"
taskkill /f /im RazerCortex.exe >nul 2>&1
reg delete "HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\Run" /v RazerCortex /f >nul 2>&1

echo [2/6] Gigabyte Control Center kapatiliyor...
taskkill /f /im GCC.exe >nul 2>&1
schtasks /change /tn GCC /disable >nul 2>&1

echo [3/6] DPI araclari kapatiliyor (WinDivert kaynagi)...
taskkill /f /im goodbyedpi.exe >nul 2>&1
taskkill /f /im winws.exe >nul 2>&1
taskkill /f /im byedpi.exe >nul 2>&1
taskkill /f /im dpitunnel.exe >nul 2>&1

echo [4/6] WinDivert surucusu kaldiriliyor...
for %%S in (WinDivert WinDivert1.4 WinDivert1.3 winpcap) do (
  sc stop %%S >nul 2>&1
  sc delete %%S >nul 2>&1
)

echo [5/6] Savunmasiz (BYOVD) suruculer kaldiriliyor...
for %%D in (cpuz165 cpuz162 cpuz149 cpuz148 uiomap gdrv3 gdrv2 iqvw64e RTCore64 MSIO MsIo64 msiocomm NTIOLib_CC_COMM NTIOLib_X64 CorsairLLAccess64 CorsairLLAccess WinRing0 WinRing0x64 inpoutx64 inpout32 AsIO3 AsIO2 CtiIo64 EIO64 RobrunKernel GENERICDRV PhyMemMonitor PMxDrv) do (
  sc stop %%D >nul 2>&1
  sc delete %%D >nul 2>&1
)
rmdir /s /q "C:\ProgramData\CPUID Software" >nul 2>&1

echo [6/6] Kontrol ediliyor...
echo.
call :svc cpuz165
call :svc cpuz162
call :svc uiomap
call :svc gdrv3
call :svc RTCore64
call :svc MSIO
call :svc WinDivert
call :proc RazerCortex.exe
call :proc GCC.exe
call :proc goodbyedpi.exe

echo.
if "!SORUN!"=="0" (
  echo SONUC: TEMIZ - oyuna girebilirsin.
) else (
  echo SONUC: RISK VAR - !SORUN! adet bulundu
  echo Bazi suruculer su an kaldirilamadi. BILGISAYARI YENIDEN BASLATIP
  echo bu dosyayi tekrar calistir.
)
echo.
echo NOT: ndisrd / WinpkFilter surucusune bu arac DOKUNMAZ (internet icin gerekli olabilir).
echo Razer Cortex ve GCC'yi geri acmak icin: GERI_AL.bat
echo.
pause
exit /b

:svc
sc query %1 2>nul | findstr /i "1060" >nul
if errorlevel 1 (echo   [RISK] %1 - YUKLU & set /a SORUN+=1) else (echo   [OK]   %1 - yok)
exit /b

:proc
tasklist /fi "imagename eq %1" 2>nul | findstr /i "%1" >nul
if errorlevel 1 (echo   [OK]   %1 - kapali) else (echo   [RISK] %1 - calisiyor & set /a SORUN+=1)
exit /b

