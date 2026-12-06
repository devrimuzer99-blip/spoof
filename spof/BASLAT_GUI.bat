@echo off
chcp 65001 >nul
cd /d "%~dp0"
if exist "%~dp0app\RobRunSpoofer.exe" (
  start "" "%~dp0app\RobRunSpoofer.exe"
  exit /b 0
)
if exist "%~dp0app\RobRunGUI.ps1" (
  powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0app\RobRunGUI.ps1"
  exit /b 0
)
echo [HATA] GUI bulunamadi. Once app\DERLE.bat calistirin.
pause