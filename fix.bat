@echo off
setlocal EnableExtensions
title ROB RUN, Steam ve Easy Anti-Cheat temizligi
cd /d "%~dp0"

net session >nul 2>&1
if not "%errorlevel%"=="0" (
    echo Yonetici izni isteniyor...
    powershell -NoProfile -ExecutionPolicy Bypass -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

set "LOG=%USERPROFILE%\Desktop\fix-log.txt"
echo ==== %DATE% %TIME% ====>>"%LOG%"
echo ROB RUN, Steam ve Easy Anti-Cheat kaldiriliyor.
echo Ayrinti: %LOG%
echo.

echo [1/6] Surecler kapatiliyor...
call :kill "steam.exe"
call :kill "steamwebhelper.exe"
call :kill "steamservice.exe"
call :kill "steamerrorreporter.exe"
call :kill "GameOverlayUI.exe"
call :kill "ROB RUN.exe"
call :kill "start_protected_game.exe"
call :kill "EasyAntiCheat.exe"
call :kill "EasyAntiCheat_EOS.exe"
call :kill "EasyAntiCheat_Setup.exe"
call :kill "EasyAntiCheat_EOS_Setup.exe"

echo [2/6] Hizmetler siliniyor...
call :delsvc "EasyAntiCheat"
call :delsvc "EasyAntiCheatSys"
call :delsvc "EasyAntiCheat_EOS"
call :delsvc "EasyAntiCheat_EOSSys"
call :delsvc "Steam Client Service"
call :kill "steam.exe"
call :kill "steamservice.exe"
call :kill "ROB RUN.exe"
call :kill "EasyAntiCheat_EOS.exe"

echo [3/6] Klasorler siliniyor...
for %%D in (C D E F G H I J K L M N O P Q R S T U V W X Y Z) do call :cleandrive %%D
call :rmdir "%ProgramFiles(x86)%\Steam"
call :rmdir "%ProgramFiles%\Steam"
call :rmdir "%ProgramFiles(x86)%\EasyAntiCheat"
call :rmdir "%ProgramFiles(x86)%\EasyAntiCheat_EOS"
call :rmdir "%ProgramFiles%\EasyAntiCheat"
call :rmdir "%ProgramFiles%\EasyAntiCheat_EOS"
call :rmdir "%ProgramData%\EasyAntiCheat"
call :rmdir "%ProgramData%\EasyAntiCheat_EOS"
call :rmdir "%ProgramData%\Easy Anti-Cheat"
call :rmdir "%LOCALAPPDATA%\Steam"
call :rmdir "%APPDATA%\Steam"
call :rmdir "%ProgramData%\Steam"
call :rmdir "%LOCALAPPDATA%\Temp\Kefir"
call :rmdir "%TEMP%\Kefir"
call :rmdir "%LOCALAPPDATA%\Kefir"
call :rmdir "%LOCALAPPDATA%\Rob Run"
call :rmdir "%LOCALAPPDATA%\ROB RUN"
call :rmdir "%USERPROFILE%\AppData\LocalLow\Kefir\ROB RUN"
dir /a /b "%USERPROFILE%\AppData\LocalLow\Kefir" 2>nul | findstr "." >nul
if errorlevel 1 call :rmdir "%USERPROFILE%\AppData\LocalLow\Kefir"

echo [4/6] Surucu dosyalari siliniyor...
call :rmfile "%SystemRoot%\System32\drivers\EasyAntiCheat.sys"
call :rmfile "%SystemRoot%\System32\drivers\EasyAntiCheat_EOS.sys"
powershell -NoProfile -ExecutionPolicy Bypass -Command "$log = Join-Path $env:USERPROFILE 'Desktop\fix-log.txt'; $raw = pnputil /enum-drivers | Out-String; foreach ($b in ($raw -split '(?=Published Name:)')) { if ($b -notmatch 'Published Name:\s*(oem\d+\.inf)') { continue }; $pub = $Matches[1]; $orig = ''; $prov = ''; if ($b -match 'Original Name:\s*(.+)') { $orig = $Matches[1].Trim() }; if ($b -match 'Provider Name:\s*(.+)') { $prov = $Matches[1].Trim() }; if ($orig -match 'EasyAntiCheat' -or $prov -match 'Easy Anti-Cheat') { Add-Content -LiteralPath $log -Value ('SURUCU: ' + $pub + ' ' + $orig); pnputil /delete-driver $pub /uninstall /force | Out-Null } }"

echo [5/6] Kayit, kisayol ve oturum kalintilari siliniyor...
call :regdel "HKCU\Software\Valve"
call :regdel "HKLM\SOFTWARE\Valve"
call :regdel "HKLM\SOFTWARE\WOW6432Node\Valve"
call :regdel "HKCU\Software\Kefir\ROB RUN"
call :regdel "HKLM\SOFTWARE\Kefir\ROB RUN"
call :regdel "HKLM\SOFTWARE\WOW6432Node\Kefir\ROB RUN"
call :regdel "HKCU\Software\EasyAntiCheat"
call :regdel "HKLM\SOFTWARE\EasyAntiCheat"
call :regdel "HKLM\SOFTWARE\WOW6432Node\EasyAntiCheat"
call :regdel "HKLM\SOFTWARE\WOW6432Node\EasyAntiCheat_EOS"
call :regdel "HKLM\SYSTEM\CurrentControlSet\Services\EasyAntiCheat"
call :regdel "HKLM\SYSTEM\CurrentControlSet\Services\EasyAntiCheatSys"
call :regdel "HKLM\SYSTEM\CurrentControlSet\Services\EasyAntiCheat_EOS"
call :regdel "HKLM\SYSTEM\CurrentControlSet\Services\EasyAntiCheat_EOSSys"
call :regdel "HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\Steam"
call :regdel "HKLM\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\Steam"
call :regdel "HKCU\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\Steam"
call :regdel "HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\Steam App 4262460"
call :regdel "HKLM\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\Steam App 4262460"
powershell -NoProfile -ExecutionPolicy Bypass -Command "$roots = @('HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall','HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall','HKCU:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall'); foreach ($r in $roots) { if (Test-Path -LiteralPath $r) { Get-ChildItem -LiteralPath $r -ErrorAction SilentlyContinue | ForEach-Object { $p = Get-ItemProperty -LiteralPath $_.PSPath -ErrorAction SilentlyContinue; if ($p.DisplayName -eq 'Steam' -or $p.DisplayName -eq 'ROB RUN' -or $p.DisplayName -like 'Easy Anti-Cheat*' -or $_.PSChildName -eq 'Steam' -or $_.PSChildName -eq 'Steam App 4262460') { Remove-Item -LiteralPath $_.PSPath -Recurse -Force -ErrorAction SilentlyContinue } } } }; Get-NetFirewallRule -ErrorAction SilentlyContinue | Where-Object { $_.DisplayName -eq 'Steam' -or $_.DisplayName -like 'Steam Web Helper*' -or $_.DisplayName -like 'Steam Client*' -or $_.DisplayName -match 'EasyAntiCheat|Easy Anti-Cheat|ROB RUN' } | Remove-NetFirewallRule -ErrorAction SilentlyContinue; cmdkey /list | ForEach-Object { if ($_ -match 'Target:\s*(.+)') { $t = $Matches[1].Trim(); if ($t -match '(?i)steam') { & cmdkey @('/delete:' + $t) | Out-Null } } }"

call :rmdir "%APPDATA%\Microsoft\Windows\Start Menu\Programs\Steam"
call :rmdir "%ProgramData%\Microsoft\Windows\Start Menu\Programs\Steam"
call :rmfile "%USERPROFILE%\Desktop\Steam.lnk"
call :rmfile "%USERPROFILE%\Desktop\ROB RUN.lnk"
call :rmfile "%USERPROFILE%\Desktop\ROB RUN.url"
call :rmfile "%PUBLIC%\Desktop\Steam.lnk"
call :rmfile "%PUBLIC%\Desktop\ROB RUN.lnk"
call :rmfile "%PUBLIC%\Desktop\ROB RUN.url"
call :rmfile "%APPDATA%\Microsoft\Internet Explorer\Quick Launch\User Pinned\TaskBar\Steam.lnk"
call :rmfile "%APPDATA%\Microsoft\Internet Explorer\Quick Launch\User Pinned\StartMenu\Steam.lnk"
del /f /q "%SystemRoot%\Prefetch\STEAM.EXE-*.pf" >nul 2>&1
del /f /q "%SystemRoot%\Prefetch\STEAMWEBHELPER.EXE-*.pf" >nul 2>&1
del /f /q "%SystemRoot%\Prefetch\STEAMSERVICE.EXE-*.pf" >nul 2>&1
del /f /q "%SystemRoot%\Prefetch\ROB RUN.EXE-*.pf" >nul 2>&1
del /f /q "%SystemRoot%\Prefetch\START_PROTECTED_GAME.EXE-*.pf" >nul 2>&1
del /f /q "%SystemRoot%\Prefetch\EASYANTICHEAT*.pf" >nul 2>&1
del /f /q "%LOCALAPPDATA%\CrashDumps\ROB RUN.exe.*.dmp" >nul 2>&1
del /f /q "%LOCALAPPDATA%\CrashDumps\steam.exe.*.dmp" >nul 2>&1
del /f /q "%LOCALAPPDATA%\CrashDumps\EasyAntiCheat*.dmp" >nul 2>&1

echo [6/6] Kontrol
echo.
echo --- Kontrol ---
call :check "%ProgramFiles(x86)%\Steam"
call :check "%ProgramFiles%\Steam"
call :check "%ProgramFiles(x86)%\EasyAntiCheat"
call :check "%ProgramFiles(x86)%\EasyAntiCheat_EOS"
call :check "%ProgramData%\EasyAntiCheat"
call :check "%ProgramData%\EasyAntiCheat_EOS"
call :check "%USERPROFILE%\AppData\LocalLow\Kefir\ROB RUN"
call :check "%APPDATA%\Microsoft\Windows\Start Menu\Programs\Steam"
call :check "%SystemRoot%\System32\drivers\EasyAntiCheat.sys"
call :check "%SystemRoot%\System32\drivers\EasyAntiCheat_EOS.sys"
echo.
echo Bitti. Ayrinti: %LOG%
echo Kilitli bir dosya kalirsa bilgisayari yeniden baslatip fix.bat dosyasini tekrar calistir.
echo.
if defined HWID_ORCHESTRATED exit /b 0
pause
exit /b 0

:cleandrive
if not exist "%~1:\" exit /b 0
call :rmdir "%~1:\Program Files (x86)\Steam\steamapps\common\Rob Run"
call :rmdir "%~1:\Program Files (x86)\Steam"
call :rmdir "%~1:\Program Files\Steam\steamapps\common\Rob Run"
call :rmdir "%~1:\Program Files\Steam"
call :rmdir "%~1:\Steam\steamapps\common\Rob Run"
if exist "%~1:\Steam\steam.exe" call :rmdir "%~1:\Steam"
if exist "%~1:\Steam\steamapps" call :rmdir "%~1:\Steam"
if exist "%~1:\SteamLibrary\steamapps" call :rmdir "%~1:\SteamLibrary"
if exist "%~1:\Games\Steam\steam.exe" call :rmdir "%~1:\Games\Steam"
if exist "%~1:\Games\Steam\steamapps" call :rmdir "%~1:\Games\Steam"
if exist "%~1:\Games\SteamLibrary\steamapps" call :rmdir "%~1:\Games\SteamLibrary"
call :rmdir "%~1:\Program Files (x86)\EasyAntiCheat"
call :rmdir "%~1:\Program Files (x86)\EasyAntiCheat_EOS"
call :rmdir "%~1:\Program Files\EasyAntiCheat"
call :rmdir "%~1:\Program Files\EasyAntiCheat_EOS"
exit /b 0

:rmdir
if "%~1"=="" exit /b 0
if not exist "%~1" exit /b 0
echo Siliniyor: %~1
echo SILINIYOR: %~1>>"%LOG%"
attrib -r -s -h "%~1" /s /d >nul 2>&1
takeown /f "%~1" /r /d Y >nul 2>&1
icacls "%~1" /grant *S-1-5-32-544:F /t /c >nul 2>&1
rd /s /q "%~1" >nul 2>&1
if exist "%~1" del /f /s /q "%~1" >nul 2>&1
if exist "%~1" rd /s /q "%~1" >nul 2>&1
if exist "%~1" (
    echo KALDI: %~1
    echo KALDI: %~1>>"%LOG%"
) else (
    echo Silindi.
    echo SILINDI: %~1>>"%LOG%"
)
exit /b 0

:rmfile
if "%~1"=="" exit /b 0
if not exist "%~1" exit /b 0
echo Siliniyor: %~1
echo SILINIYOR: %~1>>"%LOG%"
del /f /q "%~1" >nul 2>&1
if exist "%~1" (
    takeown /f "%~1" >nul 2>&1
    icacls "%~1" /grant *S-1-5-32-544:F /c >nul 2>&1
    del /f /q "%~1" >nul 2>&1
)
if exist "%~1" (
    echo KALDI: %~1
    echo KALDI: %~1>>"%LOG%"
) else (
    echo Silindi.
    echo SILINDI: %~1>>"%LOG%"
)
exit /b 0

:regdel
reg delete "%~1" /f >nul 2>&1
if "%errorlevel%"=="0" echo SILINDI KAYIT: %~1>>"%LOG%"
exit /b 0

:delsvc
sc stop "%~1" >nul 2>&1
sc delete "%~1" >nul 2>&1
exit /b 0

:kill
taskkill /f /im "%~1" >nul 2>&1
exit /b 0

:check
if exist "%~1" (
    echo KALDI: %~1
    echo KONTROL KALDI: %~1>>"%LOG%"
) else (
    echo YOK: %~1
    echo KONTROL YOK: %~1>>"%LOG%"
)
exit /b 0
