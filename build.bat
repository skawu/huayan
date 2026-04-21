@echo off
setlocal enabledelayedexpansion

:: Huayan Local Build Script (Compatible - MinGW)
:: Recommended: powershell -File tools\product\Invoke-LocalBuild.ps1

set "BUILD_TYPE=RelWithDebInfo"
set "BUILD_DIR=build\pr-bh-fix-3"
set "INSTALL_DIR=%BUILD_DIR%\install"
set "NUM_JOBS=4"
set "CMAKE=C:\Qt\Tools\CMake_64\bin\cmake.exe"
set "MAKE=C:\Qt\Tools\mingw1310_64\bin\mingw32-make.exe"
set "QT6=C:\Qt\6.8.3\mingw_64\lib\cmake"
set "MINGW=C:\Qt\Tools\mingw1310_64\bin"
set "PATH=%MINGW%;%PATH%"
set "ACTION=all"

if /i "%~1"=="-c" set ACTION=configure
if /i "%~1"=="-b" set ACTION=build
if /i "%~1"=="-i" set ACTION=install
if /i "%~2" NEQ "" set NUM_JOBS=%~2

if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"

echo === Configure ===
if "%ACTION%"=="all" (
  %CMAKE% -S . -B %BUILD_DIR% -G "MinGW Makefiles" -DCMAKE_MAKE_PROGRAM=%MAKE% -DCMAKE_BUILD_TYPE=%BUILD_TYPE% -DCMAKE_PREFIX_PATH=%QT6% -DCMAKE_INSTALL_PREFIX=%INSTALL_DIR%
  if errorlevel 1 (exit /b 1)
)

echo === Build ===
if "%ACTION%"=="all" (
  %CMAKE% --build %BUILD_DIR% --config %BUILD_TYPE% --parallel %NUM_JOBS%
  if errorlevel 1 (exit /b 1)
)

echo === Install ===
if "%ACTION%"=="all" (
  %CMAKE% --install %BUILD_DIR% --prefix %INSTALL_DIR%
  if errorlevel 1 (exit /b 1)
)

echo === Build Complete ===
goto :eof
