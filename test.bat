@echo off
rem Vice Patch - builds the mod's sources once and runs every tests\*_test.cpp against them. Needs the same compiler as build.bat.
rem A test that does not build, fails a check or crashes fails the run. Nothing here needs the game, a pad or the network.
rem
rem   test.bat               every test
rem   test.bat image_test    only the ones named
setlocal EnableExtensions
cd /d "%~dp0"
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

rmdir /s /q build\test 2>nul
mkdir build\test\obj build\test\lib
set "CL_OPTS=/nologo /std:c++17 /EHsc /MT /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS /DUNICODE /D_UNICODE /Isrc"
set "LIBS=user32.lib gdi32.lib gdiplus.lib xinput.lib winhttp.lib bcrypt.lib ole32.lib shell32.lib advapi32.lib hid.lib"

rem Every source of the DLL goes into one library. A test takes from it only what it does not define itself, so it can include a .cpp
rem to reach what is inside it, or stand in for a module.
call :compile src src
if errorlevel 1 exit /b 1
call :compile shared src\shared
if errorlevel 1 exit /b 1
call :compile shared-update src\shared\update
if errorlevel 1 exit /b 1
for /d %%D in (src\features\*) do (
  call :compile feature-%%~nxD "%%D"
  if errorlevel 1 exit /b 1
)
(for /r build\test\lib %%F in (*.obj) do echo "%%F") > build\test\objects.rsp
lib /nologo /OUT:build\test\vp.lib @build\test\objects.rsp
if errorlevel 1 exit /b 1

set "FAILED="
set "COUNT=0"
if not "%~1"=="" goto named
for %%T in (tests\*_test.cpp) do call :run %%~nT
goto summary
:named
if "%~1"=="" goto summary
call :run %~n1
shift
goto named

:summary
echo.
if defined FAILED ( echo FAILED:%FAILED% & exit /b 1 )
echo all %COUNT% tests passed
exit /b 0

:compile
mkdir "build\test\lib\%~1" 2>nul
if not exist "%~2\*.cpp" exit /b 0
cl %CL_OPTS% /c /Fo"build\test\lib\%~1\\" "%~2\*.cpp" > "build\test\lib\%~1.log"
if errorlevel 1 ( type "build\test\lib\%~1.log" & exit /b 1 )
exit /b 0

:run
set /a COUNT+=1
cl %CL_OPTS% /Fo"build\test\obj\\" /Fe"build\test\%1.exe" tests\%1.cpp build\test\vp.lib %LIBS% > build\test\%1.log 2>&1
if errorlevel 1 goto build_failed
build\test\%1.exe
set "CODE=%errorlevel%"
if "%CODE%"=="0" exit /b 0
echo %1 ended with code %CODE%
set "FAILED=%FAILED% %1"
exit /b 0
:build_failed
type build\test\%1.log
set "FAILED=%FAILED% %1"
exit /b 0
