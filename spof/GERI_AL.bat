@echo off
chcp 65001 >nul
title GERI AL - Razer Cortex + GCC  (v1.3)
cd /d "%~dp0"

net session >nul 2>&1
if %errorlevel% neq 0 (
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)

echo Razer Cortex autostart geri yaziliyor...
powershell -NoProfile -Command "$k='HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Run'; $p='%~dp0yedek\razer_run.txt'; if((Test-Path -LiteralPath $p)){ $v=(Get-Content -LiteralPath $p -Raw).Trim(); if($v){ Set-ItemProperty -LiteralPath $k -Name RazerCortex -Value $v -Force; Write-Host ('      [i] Yedekten geri yuklendi: ' + $v); exit 0 } }; Set-ItemProperty -LiteralPath $k -Name RazerCortex -Value 'C:\Program Files (x86)\Razer\Razer Cortex\RazerCortex.exe -autorun' -Force; Write-Host '      [i] Varsayilan yol yazildi'"

reg delete "HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\Run" /v RazerCortex_disabled /f >nul 2>&1
schtasks /change /tn GCC /enable >nul 2>&1

if exist "C:\Program Files (x86)\Razer\Razer Cortex\RazerCortex.exe" start "" "C:\Program Files (x86)\Razer\Razer Cortex\RazerCortex.exe" -autorun
if exist "C:\Program Files\GIGABYTE\Control Center\GCC.exe" start "" "C:\Program Files\GIGABYTE\Control Center\GCC.exe"

echo.
echo Razer Cortex ve Gigabyte GCC geri acildi.
echo NOT: Razer Cortex tekrar acilirsa cpuz165 surucusunu geri yukler ve oyunda 403 yersin.
echo Oyun oynayacagin zaman AC_TEMIZLIK.bat'i tekrar calistir.
pause