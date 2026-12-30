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
set "LIBS=user32.lib gdi32.lib gdiplus.lib"

rem Bake the instruments once. The plugin reads them straight from its resources.
cl %FLAGS% tools\makebank.cpp /Febuild\makebank.exe || exit /b 1
build\makebank.exe || exit /b 1
rc /nologo /fobuild\sounds.res src\vst3\sounds.rc || exit /b 1

cl %FLAGS% /LD build\sounds.res ^
    src\vst3\plugin.cpp src\vst3\processor.cpp ^
    src\audio\synth.cpp src\ui\editor.cpp src\ui\painting.cpp ^
    /Fedist\OpenHarmonic.vst3 /link /IMPLIB:build\OpenHarmonic.lib %LIBS% || exit /b 1
copy /y vendor\LICENSE.txt dist\Steinberg-LICENSE.txt >nul || exit /b 1

rem Exercise the same binary that goes in the installer.
cl %FLAGS% tests\host.cpp src\audio\synth.cpp /Febuild\host.exe %LIBS% || exit /b 1
build\host.exe || exit /b 1

rc /nologo /fobuild\install.res tools\install.rc || exit /b 1
cl %FLAGS% tools\install.cpp build\install.res /Fedist\Install-OpenHarmonic.exe ^
    /link /SUBSYSTEM:WINDOWS /MANIFESTUAC:"level='requireAdministrator' uiAccess='false'" ^
    user32.lib shell32.lib ole32.lib uuid.lib || exit /b 1
