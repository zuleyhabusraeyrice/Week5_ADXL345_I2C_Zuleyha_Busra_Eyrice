@echo off
setlocal
set "SRC=%~dp0..\Hafta5_I2C_ADXL345\User"
set "TEST=%~dp0test_tilt.c"
if not exist "%SRC%\tilt.c" goto missing
if not exist "%SRC%\tilt.h" goto missing
set "OUT=%TEMP%\week5_tilt_%RANDOM%_%RANDOM%"
mkdir "%OUT%" || goto fail
pushd "%OUT%" || goto fail
where cl.exe >nul 2>&1 && goto msvc
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto gcc
"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "%OUT%\vs.txt"
set "VSDIR="
set /p VSDIR=<"%OUT%\vs.txt"
del "%OUT%\vs.txt"
if not defined VSDIR goto gcc
call "%VSDIR%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
cd /d "%OUT%"
where cl.exe >nul 2>&1 || goto gcc
:msvc
cl /nologo /W4 /std:c11 /I"%SRC%" "%TEST%" "%SRC%\tilt.c" /Fetilt_test.exe
if errorlevel 1 goto donefail
goto run
:gcc
where gcc.exe >nul 2>&1 || goto nocc
gcc -std=c11 -Wall -Wextra -I"%SRC%" "%TEST%" "%SRC%\tilt.c" -o tilt_test.exe
if errorlevel 1 goto donefail
:run
.\tilt_test.exe
set "RESULT=%ERRORLEVEL%"
goto finish
:nocc
echo Visual Studio C++ Build Tools veya Windows GCC bulunamadi.
:donefail
set "RESULT=1"
:finish
popd
del /q "%OUT%\tilt_test.exe" "%OUT%\tilt.obj" "%OUT%\test_tilt.obj" 2>nul
rmdir "%OUT%" 2>nul
pause
exit /b %RESULT%
:missing
echo tests klasorunu README.md ve docs ile ayni seviyeye koy.
echo Beklenen kaynak dizini: "%SRC%"
:fail
pause
exit /b 1
