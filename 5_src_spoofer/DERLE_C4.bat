@echo off
chcp 65001 >nul
cd /d "%~dp0"
title C4 derleme
echo.
echo C4.exe derleniyor (tam surum: surucu + mapper + uygulama)...
echo.
call build.bat
if errorlevel 1 (
    echo.
    echo [HATA] Derleme basarisiz.
    echo MSVC gerekli: Visual Studio 2022 veya Build Tools + "C++ ile masaustu".
    echo Yuklu degilse: https://visualstudio.microsoft.com/visual-cpp-build-tools/
    pause
    exit /b 1
)
echo.
if exist "dist\C4.exe" (
    echo [OK] dist\C4.exe hazir - yonetici olarak calistirin.
) else (
    echo [HATA] dist\C4.exe olusmadi.
)
pause