@echo off
chcp 65001 >nul
setlocal enabledelayedexpansion
title DURUM KONTROL - Rob Run  (v1.3)
cd /d "%~dp0"

echo ============================================
echo  OYUNA HAZIRLIK KONTROLU
echo ============================================
echo.
set SORUN=0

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
call :proc winws.exe

echo.
if "!SORUN!"=="0" (
  echo SONUC: TEMIZ - oyuna girebilirsin.
) else (
  echo SONUC: RISK VAR - ^!^!^! %SORUN% adet
  echo AC_TEMIZLIK.bat dosyasini YONETICI olarak calistir.
  echo Kaldirilamayan varsa bilgisayari yeniden baslatip tekrar dene.
)
echo.
pause
exit /b

:svc
sc query %1 2>nul | findstr /i "1060" >nul
if errorlevel 1 (echo   [RISK] %1 - surucu yuklu & set /a SORUN+=1) else (echo   [OK]   %1 - yok)
exit /b

:proc
tasklist /fi "imagename eq %1" 2>nul | findstr /i "%1" >nul
if errorlevel 1 (echo   [OK]   %1 - kapali) else (echo   [RISK] %1 - calisiyor & set /a SORUN+=1)
exit /b