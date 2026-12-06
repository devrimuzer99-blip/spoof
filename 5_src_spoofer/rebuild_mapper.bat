@echo off
cd /d "%~dp0"
call scripts\find-vs.bat || exit /b 1
set "MSBUILD=%VS%\MSBuild\Current\Bin\amd64\MSBuild.exe"
if not exist "%MSBUILD%" set "MSBUILD=%VS%\MSBuild\Current\Bin\MSBuild.exe"
"%MSBUILD%" mapper.sln /p:Configuration=Release /p:Platform=x64 /m || exit /b 1
if exist "mapper\build\kdmapper.exe" copy /Y "mapper\build\kdmapper.exe" "dist\kdmapper.exe" >nul 2>&1
echo MAPPER_OK
exit /b 0