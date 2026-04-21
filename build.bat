@echo off
setlocal enabledelayedexpansion

:: Huayan Local Build Script (Compatible Entry)
:: Recommended: powershell -File tools\product\Invoke-LocalBuild.ps1

set "BUILD_TYPE=RelWithDebInfo"
set "BUILD_DIR=build\pr-bh-fix-2"
set "INSTALL_DIR=%BUILD_DIR%\install"
set "NUM_JOBS=4"
set "ACTION=all"
set "NINJA_PATH=C:\Qt\Tools\Ninja\ninja.exe"
set "CMAKE_CMD=C:\Qt\Tools\CMake_64\bin\cmake.exe"

:: Inject Ninja into PATH
if exist "%NINJA_PATH%" (
  set "PATH=%NINJA_PATH:\ninja.exe=%bin;%PATH%"
)

:: Parse args
if /i "%~1"=="-c" set ACTION=configure
if /i "%~1"=="-b" set ACTION=build
if /i "%~1"=="-i" set ACTION=install
if /i "%~1"=="-j" set "NUM_JOBS=%~2" & shift

if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
cd "%BUILD_DIR%"

echo === Configure ===
if "%ACTION%"=="all" (
  %CMAKE_CMD% .. -G Ninja -DCMAKE_MAKE_PROGRAM="%NINJA_PATH%" -DCMAKE_BUILD_TYPE=%BUILD_TYPE% -DCMAKE_PREFIX_PATH="C:\Qt\6.9.3\msvc2022_64\lib\cmake" -DCMAKE_INSTALL_PREFIX="%CD%\..\%INSTALL_DIR%"
  if errorlevel 1 (echo Configure failed ^& exit /b 1)
)

echo === Build ===
if "%ACTION%"=="all" (
  %CMAKE_CMD% --build . --config %BUILD_TYPE% --parallel %NUM_JOBS%
  if errorlevel 1 (echo Build failed ^& exit /b 1)
)

echo === Install ===
if "%ACTION%"=="all" (
  %CMAKE_CMD% --install .
  if errorlevel 1 (echo Install failed ^& exit /b 1)
)

echo === Local Build Complete ===
goto :eof
