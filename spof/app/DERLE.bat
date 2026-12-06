@echo off
chcp 65001 >nul
cd /d "%~dp0"
set CSC=%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe
if not exist "%CSC%" (
  echo [HATA] C# derleyicisi bulunamadi.
  pause
  exit /b 1
)
echo Derleniyor...
"%CSC%" /nologo /target:winexe /out:"%~dp0RobRunSpoofer.exe" ^
  /reference:System.Windows.Forms.dll ^
  /reference:System.Drawing.dll ^
  /reference:System.Management.dll ^
  "%~dp0RobRunGUI.cs"
if errorlevel 1 (
  echo Derleme basarisiz.
  pause
  exit /b 1
)
echo [OK] RobRunSpoofer.exe olusturuldu.
pause