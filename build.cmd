@echo off
setlocal
cd /d "%~dp0"
if not defined VSCMD_VER (
  for /f "tokens=*" %%i in ('"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do set "VSROOT=%%i"
)
if not defined VSCMD_VER call "%VSROOT%\Common7\Tools\VsDevCmd.bat" -host_arch=x64 -arch=x64 || exit /b 1
if not exist build mkdir build
if not exist dist mkdir dist
set "FLAGS=/nologo /std:c++17 /utf-8 /EHsc /W4 /O2 /MT /DNOMINMAX /DUNICODE /D_UNICODE /Ivendor /Isrc /Fobuild\\"
cl %FLAGS% src\makebank.cpp /Febuild\makebank.exe || exit /b 1
build\makebank.exe || exit /b 1
rc /nologo /fobuild\sounds.res src\sounds.rc || exit /b 1
cl %FLAGS% build\sounds.res /LD src\plugin.cpp src\editor.cpp /Fedist\OpenHarmonic.vst3 /link /IMPLIB:build\OpenHarmonic.lib user32.lib gdi32.lib gdiplus.lib || exit /b 1
copy /y vendor\LICENSE.txt dist\Steinberg-LICENSE.txt >nul
cl %FLAGS% tests\host.cpp /Febuild\host.exe user32.lib gdi32.lib gdiplus.lib || exit /b 1
build\host.exe || exit /b 1
rc /nologo /fobuild\install.res src\install.rc || exit /b 1
cl %FLAGS% src\install.cpp build\install.res /Fedist\Install-OpenHarmonic.exe /link /SUBSYSTEM:WINDOWS /MANIFESTUAC:"level='requireAdministrator' uiAccess='false'" user32.lib shell32.lib ole32.lib uuid.lib || exit /b 1
