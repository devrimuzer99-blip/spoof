@echo off
chcp 65001 >nul
title HWID CHANGER - Rob Run / Kefir  (v1.3)
cd /d "%~dp0"

if not exist "%~dp0HWID_CHANGER.ps1" (
  echo [HATA] HWID_CHANGER.ps1 bulunamadi.
  echo Bu dosyayi ZIP'ten cikardiginiz klasorde calistirin.
  pause
  exit /b 1
)

net session >nul 2>&1
if %errorlevel% neq 0 (
  echo Yonetici izni isteniyor...
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)

powershell -NoProfile -ExecutionPolicy Bypass -NoExit -File "%~dp0HWID_CHANGER.ps1"
pause