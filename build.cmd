@echo off
rem ============================================================================
rem Huayan 统一构建入口（Windows Batch）
rem
rem 唯一构建链： build.cmd -> CMake Script Mode -> CMakePresets -> CMake/CTest/CPack
rem 本入口不依赖 Python、PowerShell 或任何第三方包管理器。
rem
rem 用法：
rem   build.cmd doctor  [选项]     环境与工具链体检
rem   build.cmd dev     [选项]     configure + build + 单元测试
rem   build.cmd verify  [选项]     dev + 边界/契约/集成测试 + install-smoke
rem   build.cmd release [选项]     verify + install + package + 制品校验与报告
rem   build.cmd clean   [选项]     清理构建与安装目录
rem   build.cmd help                显示帮助
rem
rem 选项：
rem   --scope <name>      backend-local | designer | runtime-minimal |
rem                       desktop-core | gateway-dev | full-platform
rem   --config <name>     Debug | Release
rem   --platform <name>   win-msvc | win-mingw | linux-gcc（默认按宿主推断）
rem   --preset <name>     直接指定 CMakePresets 名称，覆盖上述三项组合
rem   --qt-prefix <path>  Qt 6.8.3 前缀目录（等价于 CMAKE_PREFIX_PATH）
rem   --jobs <n>          并行编译任务数
rem   --verbose           输出详细命令
rem ============================================================================

setlocal EnableExtensions EnableDelayedExpansion

set "HY_ROOT=%~dp0"
if "%HY_ROOT:~-1%"=="\" set "HY_ROOT=%HY_ROOT:~0,-1%"

rem ── 1. 读取动作 ────────────────────────────────────────────────────────────
set "HY_ACTION=%~1"
if not defined HY_ACTION set "HY_ACTION=help"
shift

if /i "%HY_ACTION%"=="-h"     set "HY_ACTION=help"
if /i "%HY_ACTION%"=="--help" set "HY_ACTION=help"
if /i "%HY_ACTION%"=="/?"     set "HY_ACTION=help"

if /i "%HY_ACTION%"=="help" (
    call :usage
    endlocal & exit /b 0
)

set "HY_VALID=0"
for %%A in (doctor dev verify release clean) do (
    if /i "%HY_ACTION%"=="%%A" set "HY_VALID=1"
)
if "%HY_VALID%"=="0" (
    echo [FAIL] 未知命令: %HY_ACTION%
    echo.
    call :usage
    endlocal & exit /b 2
)

rem ── 2. 解析选项 ────────────────────────────────────────────────────────────
set "HY_SCOPE="
set "HY_CONFIG="
set "HY_PLATFORM="
set "HY_PRESET="
set "HY_QT_PREFIX="
set "HY_JOBS="
set "HY_VERBOSE=OFF"

:parse_args
if "%~1"=="" goto parse_done
set "HY_ARG=%~1"

if /i "%HY_ARG%"=="--scope"     ( set "HY_SCOPE=%~2"     & shift & shift & goto parse_args )
if /i "%HY_ARG%"=="--config"    ( set "HY_CONFIG=%~2"    & shift & shift & goto parse_args )
if /i "%HY_ARG%"=="--platform"  ( set "HY_PLATFORM=%~2"  & shift & shift & goto parse_args )
if /i "%HY_ARG%"=="--preset"    ( set "HY_PRESET=%~2"    & shift & shift & goto parse_args )
if /i "%HY_ARG%"=="--qt-prefix" ( set "HY_QT_PREFIX=%~2" & shift & shift & goto parse_args )
if /i "%HY_ARG%"=="--jobs"      ( set "HY_JOBS=%~2"      & shift & shift & goto parse_args )
if /i "%HY_ARG%"=="--verbose"   ( set "HY_VERBOSE=ON"    & shift & goto parse_args )

echo [FAIL] 未知选项: %HY_ARG%
echo.
call :usage
endlocal & exit /b 2

:parse_done

rem ── 3. 定位 CMake ──────────────────────────────────────────────────────────
set "HY_CMAKE="
where cmake >nul 2>nul && set "HY_CMAKE=cmake"
if not defined HY_CMAKE (
    for %%P in (
        "%ProgramFiles%\CMake\bin\cmake.exe"
        "%ProgramFiles(x86)%\CMake\bin\cmake.exe"
        "%ProgramFiles%\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
        "%ProgramFiles%\Microsoft Visual Studio\2022\Professional\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
        "%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
        "%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
    ) do (
        if not defined HY_CMAKE if exist %%P set "HY_CMAKE=%%~P"
    )
)
if not defined HY_CMAKE (
    echo [FAIL] 未找到 cmake。请安装 CMake 3.25 或更高版本并加入 PATH。
    echo        下载： https://cmake.org/download/
    endlocal & exit /b 3
)

rem ── 4. 转交 CMake Script Mode ──────────────────────────────────────────────
rem 注意：不使用统一参数字符串二次展开（%HY_ARGS% 会把含空格路径拆参）。
rem 每个 -D 参数都用双引号整体包裹为单个 argv，路径内的空格被安全保留。
set "HY_SCRIPT=%HY_ROOT%\cmake\scripts\HuayanBuild.cmake"
if not exist "%HY_SCRIPT%" (
    echo [FAIL] 缺少构建脚本: %HY_SCRIPT%
    endlocal & exit /b 4
)

rem 构造可选 -D 片段，每个片段作为独立引号 token（值含空格也不拆）
set "HY_QT_ARG="
if defined HY_QT_PREFIX set "HY_QT_ARG=-D"HUAYAN_QT_PREFIX=%HY_QT_PREFIX%""

set "HY_PRESET_ARG="
if defined HY_PRESET set "HY_PRESET_ARG=-D"HUAYAN_PRESET=%HY_PRESET%""

set "HY_SCOPE_ARG="
if defined HY_SCOPE set "HY_SCOPE_ARG=-D"HUAYAN_SCOPE=%HY_SCOPE%""

set "HY_CONFIG_ARG="
if defined HY_CONFIG set "HY_CONFIG_ARG=-D"HUAYAN_CONFIG=%HY_CONFIG%""

set "HY_PLATFORM_ARG="
if defined HY_PLATFORM set "HY_PLATFORM_ARG=-D"HUAYAN_PLATFORM=%HY_PLATFORM%""

set "HY_JOBS_ARG="
if defined HY_JOBS set "HY_JOBS_ARG=-D"HUAYAN_JOBS=%HY_JOBS%""

if "%HY_VERBOSE%"=="ON" (
    echo [CMD] "%HY_CMAKE%" -DHUAYAN_ACTION=%HY_ACTION% -DHUAYAN_ROOT="%HY_ROOT%" -DHUAYAN_VERBOSE=%HY_VERBOSE% %HY_SCOPE_ARG% %HY_CONFIG_ARG% %HY_PLATFORM_ARG% %HY_PRESET_ARG% %HY_QT_ARG% %HY_JOBS_ARG% -P "%HY_SCRIPT%"
)

rem HUAYAN_ROOT 恒定存在，始终加引号包裹以保留仓库路径中的空格
"%HY_CMAKE%" -DHUAYAN_ACTION=%HY_ACTION% -DHUAYAN_ROOT="%HY_ROOT%" -DHUAYAN_VERBOSE=%HY_VERBOSE% %HY_SCOPE_ARG% %HY_CONFIG_ARG% %HY_PLATFORM_ARG% %HY_PRESET_ARG% %HY_QT_ARG% %HY_JOBS_ARG% -P "%HY_SCRIPT%"
set "HY_RC=%ERRORLEVEL%"

endlocal & exit /b %HY_RC%

rem ── 帮助 ───────────────────────────────────────────────────────────────────
:usage
echo Huayan 统一构建入口
echo.
echo   build.cmd ^<command^> [options]
echo.
echo 命令：
echo   doctor    环境与工具链体检（Qt Kit / 编译器 / CMake / Ninja / 依赖锁）
echo   dev       configure + build + 单元测试
echo   verify    dev + 边界/契约/集成测试 + install + install-smoke
echo   release   verify + package + 干净目录 smoke + manifest/SBOM/license/SHA-256
echo   clean     清理构建与安装目录
echo   help      显示本帮助
echo.
echo 选项：
echo   --scope ^<name^>      backend-local ^| designer ^| runtime-minimal ^|
echo                       desktop-core ^| gateway-dev ^| full-platform
echo   --config ^<name^>     Debug ^| Release
echo   --platform ^<name^>   win-msvc ^| win-mingw ^| linux-gcc
echo   --preset ^<name^>     直接指定 CMakePresets 名称
echo   --qt-prefix ^<path^>  Qt 6.8.3 前缀目录
echo   --jobs ^<n^>          并行编译任务数
echo   --verbose           输出详细命令
echo.
echo 示例：
echo   build.cmd doctor
echo   build.cmd dev --scope desktop-core --config Debug
echo   build.cmd verify --scope full-platform --platform win-msvc
echo   build.cmd release --scope full-platform --config Release
goto :eof
