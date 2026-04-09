@echo off
rem Huayan SCADA 顶层构建脚本
rem 正式构建入口是顶层 CMake；此脚本仅用于开发期快捷构建与安装。

echo 开始基于 Qt6 的 Huayan SCADA System 构建

set PLATFORM=windows
echo 检测到平台: %PLATFORM%

echo 正在搜索 Qt6 安装...

set QT6_DIR=

for /F "tokens=*" %%i in ('dir "C:\Qt\6.*" /AD /B 2^>nul') do (
  for /F "tokens=*" %%j in ('dir "C:\Qt\%%i\*" /AD /B 2^>nul') do (
    if exist "C:\Qt\%%i\%%j\bin\cmake.exe" (
      set "QT6_DIR=C:\Qt\%%i\%%j"
      goto :found_qt
    )
  )
)

for /F "tokens=*" %%i in ('dir "%USERPROFILE%\Qt\6.*" /AD /B 2^>nul') do (
  for /F "tokens=*" %%j in ('dir "%USERPROFILE%\Qt\%%i\*" /AD /B 2^>nul') do (
    if exist "%USERPROFILE%\Qt\%%i\%%j\bin\cmake.exe" (
      set "QT6_DIR=%USERPROFILE%\Qt\%%i\%%j"
      goto :found_qt
    )
  )
)

:found_qt
if "%QT6_DIR%"=="" (
  echo 错误: 无法找到 Qt6 安装。请先安装 Qt 6.8 或更高版本。
  exit /b 1
)

echo 找到 Qt6 位置: %QT6_DIR%

set "PATH=%QT6_DIR%\bin;%PATH%"
set "PATH=%QT6_DIR%\lib;%PATH%"

set BUILD_TYPE=Release
set BUILD_DIR=build
set INSTALL_DIR=build\install
set CLEAN_ONLY=false
set REBUILD=false
set DISTCLEAN=false
set INSTALL_AFTER_BUILD=false
set NUM_JOBS=4

:arg_loop
if "%~1"=="" goto :after_args
if "%~1"=="-d" set BUILD_TYPE=Debug
if "%~1"=="--debug" set BUILD_TYPE=Debug
if "%~1"=="-r" set BUILD_TYPE=Release
if "%~1"=="--release" set BUILD_TYPE=Release
if "%~1"=="-c" set CLEAN_ONLY=true
if "%~1"=="--clean" set CLEAN_ONLY=true
if "%~1"=="--rebuild" set REBUILD=true
if "%~1"=="--distclean" set DISTCLEAN=true
if "%~1"=="-i" set INSTALL_AFTER_BUILD=true
if "%~1"=="--install" set INSTALL_AFTER_BUILD=true
if "%~1"=="-j" set NUM_JOBS=%2& shift
if "%~1"=="--jobs" set NUM_JOBS=%2& shift
if "%~1"=="-b" set BUILD_DIR=%2& shift
if "%~1"=="--build-dir" set BUILD_DIR=%2& shift
if "%~1"=="--install-dir" set INSTALL_DIR=%2& shift
if "%~1"=="-q" set QT6_DIR=%2& shift
if "%~1"=="--qt-path" set QT6_DIR=%2& shift
if "%~1"=="-h" goto :show_help
if "%~1"=="--help" goto :show_help
shift
goto :arg_loop

:show_help
echo 用法: %0 [选项]
echo 选项:
echo   -d, --debug       Debug 模式构建
echo   -r, --release     Release 模式构建（默认）
echo   -c, --clean       清理构建目录
echo   --rebuild         清理后重新构建
echo   --distclean       清理构建目录和安装目录
echo   -i, --install     构建后安装应用程序
echo   -j, --jobs N      并行作业数（默认 4）
echo   -b, --build-dir   构建目录（默认 build）
echo   --install-dir     安装目录（默认 build\install）
echo   -q, --qt-path     Qt6 安装路径（默认自动检测）
echo   -h, --help        显示帮助信息
exit /b 0

:after_args

echo 构建配置:
echo   平台: %PLATFORM%
echo   Qt6 路径: %QT6_DIR%
echo   构建类型: %BUILD_TYPE%
echo   构建目录: %BUILD_DIR%
echo   安装目录: %INSTALL_DIR%
echo   构建后安装? %INSTALL_AFTER_BUILD%
echo   并行作业数? %NUM_JOBS%

if "%DISTCLEAN%"=="true" (
  if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
  if exist "%INSTALL_DIR%" rmdir /s /q "%INSTALL_DIR%"
  echo 分布式清理完成
  exit /b 0
)

if "%CLEAN_ONLY%"=="true" (
  if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
  echo 清理完成
  exit /b 0
)

if "%REBUILD%"=="true" (
  if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
)

if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"

cd "%BUILD_DIR%"
set CMAKE_CMD=cmake
if exist "%QT6_DIR%\bin\cmake.exe" set CMAKE_CMD=%QT6_DIR%\bin\cmake.exe

%CMAKE_CMD% .. -DCMAKE_PREFIX_PATH="%QT6_DIR%" -DCMAKE_BUILD_TYPE="%BUILD_TYPE%" -DCMAKE_INSTALL_PREFIX="%CD%\..\%INSTALL_DIR%"
if errorlevel 1 (
  echo CMake 配置失败
  cd ..
  exit /b 1
)

%CMAKE_CMD% --build . --parallel %NUM_JOBS%
if errorlevel 1 (
  echo 构建失败
  cd ..
  exit /b 1
)

cd ..

if "%INSTALL_AFTER_BUILD%"=="true" (
  cd "%BUILD_DIR%"
  %CMAKE_CMD% --install .
  if errorlevel 1 (
    echo 安装失败
    cd ..
    exit /b 1
  )
  cd ..
)

echo 构建完成
