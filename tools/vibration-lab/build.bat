@echo off
rem Vice Patch - builds the vibration lab (build\vibration-lab\VibrationLab.exe) and opens it: the mod's vibration code with sliders, no game needed.
rem Needs the same compiler as the build.bat in the repository root.
rem
rem   tools\vibration-lab\build.bat           build and open
rem   tools\vibration-lab\build.bat no-run    only build
setlocal EnableExtensions
cd /d "%~dp0..\.."
where cl >nul 2>&1
if not errorlevel 1 goto have_cl
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
setlocal EnableDelayedExpansion
for /f "usebackq delims=" %%I in (`""!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath"`) do if exist "%%I\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%%I\VC\Auxiliary\Build\vcvars64.bat"
endlocal & set "VCVARS=%VCVARS%"
if not defined VCVARS ( echo Visual Studio's C++ compiler was not found. & exit /b 1 )
set "PATH=%PATH%;%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
call "%VCVARS%" >nul
:have_cl

mkdir build\vibration-lab 2>nul
cl /nologo /std:c++17 /O2 /EHsc /MT /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS /DUNICODE /D_UNICODE /Isrc /Fo"build\vibration-lab\\" /Fe"build\vibration-lab\VibrationLab.exe" tools\vibration-lab\vibration_lab.cpp src\shared\effect.cpp src\shared\rumble.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib comctl32.lib hid.lib xinput.lib
if errorlevel 1 ( echo Build failed. Is the lab still open? & exit /b 1 )
echo Built build\vibration-lab\VibrationLab.exe
if /i not "%~1"=="no-run" start "" build\vibration-lab\VibrationLab.exe
exit /b 0
