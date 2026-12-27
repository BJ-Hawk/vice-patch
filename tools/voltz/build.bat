@echo off
rem Voltz - builds build\Voltz.exe and opens it. Needs the compiler the mod is built with.
rem
rem   build.bat           build and open
rem   build.bat no-run    only build
setlocal EnableExtensions
cd /d "%~dp0"
call scripts\env.bat || exit /b 1

mkdir build\obj 2>nul
rc /nologo /fo build\app.res assets\app.rc
if errorlevel 1 exit /b 1
rem The effects and the player are the mod's own, taken from its sources: what Voltz plays is what the game plays.
cl /nologo /std:c++17 /O2 /EHsc /MT /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS /DUNICODE /D_UNICODE /DNOMINMAX /Isrc /I..\..\src ^
   /Fo"build\obj\\" /Fe"build\Voltz.exe" src\main.cpp src\app\*.cpp src\core\*.cpp src\i18n\*.cpp src\input\*.cpp src\ui\*.cpp ^
   ..\..\src\shared\effect.cpp ..\..\src\shared\rumble.cpp build\app.res ^
   /link /SUBSYSTEM:WINDOWS /MANIFEST:NO user32.lib gdi32.lib gdiplus.lib comdlg32.lib shell32.lib advapi32.lib dwmapi.lib hid.lib xinput.lib
if errorlevel 1 ( echo Build failed. Is Voltz still open? & exit /b 1 )
echo Built build\Voltz.exe
if /i not "%~1"=="no-run" start "" build\Voltz.exe
exit /b 0
