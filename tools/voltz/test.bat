@echo off
rem Voltz - builds and runs tests\*_test.cpp. No pad or game is needed, no window is shown and no motor is run.
setlocal EnableExtensions
cd /d "%~dp0"
call scripts\env.bat || exit /b 1

mkdir build\test\obj 2>nul
del /q build\test\obj\*.obj build\test\voltz.lib 2>nul
set FLAGS=/nologo /std:c++17 /EHsc /MT /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS /DUNICODE /D_UNICODE /DNOMINMAX /Isrc /I..\..\src
rem The program but for its window, built once for all the tests.
cl %FLAGS% /c /Fo"build\test\obj\\" src\app\*.cpp src\core\*.cpp src\i18n\*.cpp src\input\*.cpp src\ui\*.cpp ^
   ..\..\src\shared\effect.cpp ..\..\src\shared\rumble.cpp > build\test\build.log 2>&1
if errorlevel 1 ( type build\test\build.log & exit /b 1 )
lib /nologo /out:build\test\voltz.lib build\test\obj\*.obj >nul || exit /b 1
rc /nologo /fo build\test\app.res assets\app.rc || exit /b 1

set "FAILED="
for %%T in (tests\*_test.cpp) do call :run %%~nT
if defined FAILED ( echo FAILED:%FAILED% & exit /b 1 )
echo all Voltz tests passed
exit /b 0

:run
cl %FLAGS% /Fo"build\test\\" /Fe"build\test\%1.exe" tests\%1.cpp build\test\voltz.lib build\test\app.res ^
   user32.lib gdi32.lib gdiplus.lib comdlg32.lib shell32.lib advapi32.lib dwmapi.lib hid.lib xinput.lib version.lib /link /MANIFEST:NO > build\test\%1.log 2>&1
if errorlevel 1 ( type build\test\%1.log & set "FAILED=%FAILED% %1" & exit /b 0 )
build\test\%1.exe || set "FAILED=%FAILED% %1"
exit /b 0
