@echo off
setlocal enabledelayedexpansion
chcp 65001 >nul

echo === Huayan Local Build ===

set "BUILD_TYPE=RelWithDebInfo"
set "BUILD_DIR=build\pr-bh-fix"
set "INSTALL_DIR=%BUILD_DIR%\install"
set "NUM_JOBS=4"
set "ACTION=all"

:: Detect Qt6 path
set "QT6_DIR="
for %%i in (6.9.3 6.9.2 6.9.1 6.9.0 6.8.3 6.8.2 6.8.1 6.8.0) do (
  for %%j in (msvc2022_64 msvc2019_64 msvc2022_x64) do (
    if exist "C:\Qt\%%i\%%j\bin\qt6core.dll" set "QT6_DIR=C:\Qt\%%i\%%j"
  )
)
if "%QT6_DIR%"=="" (
  echo ERROR: Qt6 not found
  exit /b 1
)
echo Qt6 path: %QT6_DIR%

:: Add Qt bin to PATH for ninja.exe
set "PATH=%QT6_DIR%\bin;%PATH%"

set "CMAKE_CMD=cmake"
if exist "%QT6_DIR%\bin\cmake.exe" set CMAKE_CMD=%QT6_DIR%\bin\cmake.exe

:: Parse args
if /i "%~1"=="-c" set ACTION=configure
if /i "%~1"=="-b" set ACTION=build
if /i "%~1"=="-i" set ACTION=install
if not "%~2"=="" set NUM_JOBS=%~2

if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
cd "%BUILD_DIR%"

if "%ACTION%"=="configure" (
  echo === Configure ===
  %CMAKE_CMD% .. -DCMAKE_PREFIX_PATH="%QT6_DIR%" -DCMAKE_BUILD_TYPE=%BUILD_TYPE% -DCMAKE_INSTALL_PREFIX="%CD%\..\%INSTALL_DIR%"
  if errorlevel 1 (echo Configure failed ^& exit /b 1)
  goto :done
)

if "%ACTION%"=="build" (
  echo === Build ===
  %CMAKE_CMD% --build . --parallel %NUM_JOBS%
  if errorlevel 1 (echo Build failed ^& exit /b 1)
  goto :done
)

if "%ACTION%"=="install" (
  echo === Install ===
  %CMAKE_CMD% --install .
  if errorlevel 1 (echo Install failed ^& exit /b 1)
  goto :done
)

echo === Configure ===
%CMAKE_CMD% .. -DCMAKE_PREFIX_PATH="%QT6_DIR%" -DCMAKE_BUILD_TYPE=%BUILD_TYPE% -DCMAKE_INSTALL_PREFIX="%CD%\..\%INSTALL_DIR%"
if errorlevel 1 (echo Configure failed ^& exit /b 1)

echo === Build ===
%CMAKE_CMD% --build . --parallel %NUM_JOBS%
if errorlevel 1 (echo Build failed ^& exit /b 1)

echo === Install ===
%CMAKE_CMD% --install .
if errorlevel 1 (echo Install failed ^& exit /b 1)

:done
echo === Build Complete ===
goto :eof
