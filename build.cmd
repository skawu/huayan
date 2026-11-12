#!/bin/sh
echo \" <<'__HUAYAN_POLYGLOT__' >/dev/null ">NUL "
@rem 双语入口（对齐 Eclipse 4diac compile.cmd）：首行 #!/bin/sh 供 POSIX 原生执行；
@rem 第 2 行 echo + 引号内 <<'__HUAYAN_POLYGLOT__' 在 sh 下是吃掉的 heredoc（跳过分批段），
@rem 在 cmd 下仅向 NUL 回显、无副作用；Windows 首行会打印一次无害的 "'#!' is not recognized"。
@echo off
rem #2700 Windows UTF-8 console contract: switch to 65001 before any Chinese output, restore caller codepage before exit.
set "HY_ORIG_CP=65001"
for /f "delims=" %%i in ('chcp') do set "HY_CP_LINE=%%i"
for /f "tokens=2 delims=:" %%j in ("%HY_CP_LINE%") do set "HY_ORIG_CP=%%j"
set "HY_ORIG_CP=%HY_ORIG_CP: =%"
if not defined HY_ORIG_CP set "HY_ORIG_CP=65001"
set "HY_RC=0"
chcp 65001 >nul 2>&1
rem ============================================================================
rem Huayan 统一构建入口（Windows Batch / POSIX Shell）
rem
rem 唯一公开入口与构建链： build.cmd -> CMake Script Mode -> CMakePresets -> CMake/CTest/CPack
rem 默认 Development Kit 以 Qt SDK Root 为工具分发锚点，优先复用 Tools/CMake/Ninja；
rem 系统工具保持 fallback，最低兼容基线仍为 Ubuntu 22.04 / CMake 3.22。
rem ============================================================================

setlocal EnableExtensions EnableDelayedExpansion
set "HY_ROOT=%~dp0"
if "%HY_ROOT:~-1%"=="\" set "HY_ROOT=%HY_ROOT:~0,-1%"
rem Path-safety: Windows 根目录必须是 build.cmd 所在目录（仓库根），
rem 严禁任何对 "build"/"builder" 子串的字符串删除或回溯，避免相对路径解析错误。
for %%P in ("%HY_ROOT%") do set "_HY_ROOT_NAME=%%~nxP"
if "%_HY_ROOT_NAME%"=="build" (
    echo [FAIL] build.cmd 必须位于仓库根目录，不能放在 build/ 子目录内。
    set "HY_RC=3" & goto :HY_EXIT
)
if "%_HY_ROOT_NAME%"=="builder" (
    echo [FAIL] build.cmd 必须位于仓库根目录，不能放在 builder/ 子目录内。
    set "HY_RC=3" & goto :HY_EXIT
)
set "HY_ACTION=%~1"
if not defined HY_ACTION set "HY_ACTION=help"
shift
if /i "%HY_ACTION%"=="-h"     set "HY_ACTION=help"
if /i "%HY_ACTION%"=="--help" set "HY_ACTION=help"
if /i "%HY_ACTION%"=="/?"     set "HY_ACTION=help"
if /i "%HY_ACTION%"=="help" (
    call :usage
    set "HY_RC=0" & goto :HY_EXIT
)
set "HY_VALID=0"
for %%A in (doctor dev verify release clean) do (
    if /i "%HY_ACTION%"=="%%A" set "HY_VALID=1"
)
if "%HY_VALID%"=="0" (
    echo [FAIL] 未知命令: %HY_ACTION%
    echo.
    call :usage
    set "HY_RC=2" & goto :HY_EXIT
)
set "HY_SCOPE="
set "HY_CONFIG="
set "HY_PLATFORM="
set "HY_PRESET="
set "HY_QT_PREFIX="
set "HY_JOBS="
set "HY_VERBOSE=OFF"
set "HY_DIAGNOSE="
:parse_args
if "%~1"=="" goto parse_done
set "HY_ARG=%~1"
if /i "%HY_ARG%"=="--scope" (
    if "%~2"=="" goto missing_value
    set "HY_SCOPE=%~2"
    shift
    shift
    goto parse_args
)
if /i "%HY_ARG%"=="--config" (
    if "%~2"=="" goto missing_value
    set "HY_CONFIG=%~2"
    shift
    shift
    goto parse_args
)
if /i "%HY_ARG%"=="--platform" (
    if "%~2"=="" goto missing_value
    set "HY_PLATFORM=%~2"
    shift
    shift
    goto parse_args
)
if /i "%HY_ARG%"=="--preset" (
    if "%~2"=="" goto missing_value
    set "HY_PRESET=%~2"
    shift
    shift
    goto parse_args
)
if /i "%HY_ARG%"=="--qt-prefix" (
    if "%~2"=="" goto missing_value
    set "HY_QT_PREFIX=%~2"
    shift
    shift
    goto parse_args
)
if /i "%HY_ARG%"=="--jobs" (
    if "%~2"=="" goto missing_value
    set "HY_JOBS=%~2"
    shift
    shift
    goto parse_args
)
if /i "%HY_ARG%"=="--verbose" ( set "HY_VERBOSE=ON" & shift & goto parse_args )
if /i "%HY_ARG%"=="--diagnose" ( set "HY_DIAGNOSE=ON" & shift & goto parse_args )
echo [FAIL] 未知选项: %HY_ARG%
echo.
call :usage
set "HY_RC=2" & goto :HY_EXIT
:missing_value
echo [FAIL] 选项 %HY_ARG% 缺少取值
set "HY_RC=2" & goto :HY_EXIT
:parse_done

rem ── Development Kit bootstrap：先解析 Qt SDK Root，再选择 CMake/Ninja ─────
set "HY_QT_SDK_ROOT="
if defined HY_QT_PREFIX call :qt_sdk_root_from_kit "%HY_QT_PREFIX%"
if not defined HY_QT_SDK_ROOT if defined QTDIR call :qt_sdk_root_from_kit "%QTDIR%"
if not defined HY_QT_SDK_ROOT if defined Qt6_DIR call :qt_sdk_root_from_qt6_dir "%Qt6_DIR%"
if not defined HY_QT_SDK_ROOT (
    for %%Q in (qmake6.exe qmake.exe) do if not defined HY_QT_SDK_ROOT (
        for /f "delims=" %%I in ('where %%Q 2^>nul') do if not defined HY_QT_SDK_ROOT call :qt_sdk_root_from_qmake "%%I"
    )
)
if not defined HY_QT_SDK_ROOT (
    for %%Q in (qtpaths6.exe qtpaths.exe) do if not defined HY_QT_SDK_ROOT (
        for /f "delims=" %%I in ('where %%Q 2^>nul') do if not defined HY_QT_SDK_ROOT call :qt_sdk_root_from_qtpaths "%%I"
    )
)
if not defined HY_QT_SDK_ROOT if exist "%SystemDrive%\Qt\Tools" set "HY_QT_SDK_ROOT=%SystemDrive%\Qt"
if not defined HY_QT_SDK_ROOT if defined USERPROFILE if exist "%USERPROFILE%\Qt\Tools" set "HY_QT_SDK_ROOT=%USERPROFILE%\Qt"

set "HY_CMAKE="
set "HY_CMAKE_SOURCE="
if defined HUAYAN_CMAKE (
    if exist "%HUAYAN_CMAKE%" (
        set "HY_CMAKE=%HUAYAN_CMAKE%"
        set "HY_CMAKE_SOURCE=explicit"
    ) else (
        echo [FAIL] HUAYAN_CMAKE 指定的 CMake 不存在: %HUAYAN_CMAKE%
        set "HY_RC=3" & goto :HY_EXIT
    )
)
rem Qt SDK 实际子目录为 Tools\CMake_64（部分版本不含 Tools\CMake），优先探测。
if not defined HY_CMAKE if defined HY_QT_SDK_ROOT if exist "%HY_QT_SDK_ROOT%\Tools\CMake_64\bin\cmake.exe" (
    set "HY_CMAKE=%HY_QT_SDK_ROOT%\Tools\CMake_64\bin\cmake.exe"
    set "HY_CMAKE_SOURCE=Qt SDK"
)
if not defined HY_CMAKE if defined HY_QT_SDK_ROOT if exist "%HY_QT_SDK_ROOT%\Tools\CMake\bin\cmake.exe" (
    set "HY_CMAKE=%HY_QT_SDK_ROOT%\Tools\CMake\bin\cmake.exe"
    set "HY_CMAKE_SOURCE=Qt SDK"
)
if not defined HY_CMAKE (
    for /f "delims=" %%I in ('where cmake 2^>nul') do if not defined HY_CMAKE (
        set "HY_CMAKE=%%I"
        set "HY_CMAKE_SOURCE=PATH/System"
    )
)
if not defined HY_CMAKE (
    for %%P in (
        "%ProgramFiles%\CMake\bin\cmake.exe"
        "%ProgramFiles(x86)%\CMake\bin\cmake.exe"
        "%ProgramFiles%\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
        "%ProgramFiles%\Microsoft Visual Studio\2022\Professional\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
        "%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
        "%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
    ) do (
        if not defined HY_CMAKE if exist %%P (
            set "HY_CMAKE=%%~P"
            set "HY_CMAKE_SOURCE=System fallback"
        )
    )
)
if not defined HY_CMAKE (
    echo [FAIL] 未找到 CMake。优先检查 Qt SDK Tools/CMake；fallback 最低要求 CMake 3.22。
    set "HY_RC=3" & goto :HY_EXIT
)

set "HY_NINJA="
set "HY_NINJA_SOURCE="
if defined HUAYAN_NINJA (
    if exist "%HUAYAN_NINJA%" (
        set "HY_NINJA=%HUAYAN_NINJA%"
        set "HY_NINJA_SOURCE=explicit"
    ) else (
        echo [FAIL] HUAYAN_NINJA 指定的 Ninja 不存在: %HUAYAN_NINJA%
        set "HY_RC=3" & goto :HY_EXIT
    )
)
if not defined HY_NINJA if defined HY_QT_SDK_ROOT if exist "%HY_QT_SDK_ROOT%\Tools\Ninja\ninja.exe" (
    set "HY_NINJA=%HY_QT_SDK_ROOT%\Tools\Ninja\ninja.exe"
    set "HY_NINJA_SOURCE=Qt SDK"
)
if not defined HY_NINJA (
    for /f "delims=" %%I in ('where ninja 2^>nul') do if not defined HY_NINJA (
        set "HY_NINJA=%%I"
        set "HY_NINJA_SOURCE=PATH/System"
    )
)
if defined HY_NINJA (
    for %%I in ("%HY_NINJA%") do set "HY_NINJA_DIR=%%~dpI"
    set "PATH=!HY_NINJA_DIR!;!PATH!"
)

set "HY_SCRIPT=%HY_ROOT%\cmake\scripts\HuayanBuild.cmake"
if not exist "%HY_SCRIPT%" (
    echo [FAIL] 缺少构建脚本: %HY_SCRIPT%
    set "HY_RC=4" & goto :HY_EXIT
)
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
set "HY_SDK_ROOT_ARG="
if defined HY_QT_SDK_ROOT set "HY_SDK_ROOT_ARG=-D"HUAYAN_QT_SDK_ROOT_HINT=%HY_QT_SDK_ROOT%""
set "HY_CMAKE_SOURCE_ARG=-D"HUAYAN_CMAKE_SOURCE=%HY_CMAKE_SOURCE%""
set "HY_NINJA_ARG="
if defined HY_NINJA set "HY_NINJA_ARG=-D"HUAYAN_NINJA_PATH_HINT=%HY_NINJA%""
set "HY_NINJA_SOURCE_ARG="
if defined HY_NINJA_SOURCE set "HY_NINJA_SOURCE_ARG=-D"HUAYAN_NINJA_SOURCE=%HY_NINJA_SOURCE%""
set "HY_DIAGNOSE_ARG="
if defined HY_DIAGNOSE set "HY_DIAGNOSE_ARG=-D"HUAYAN_DIAGNOSE=%HY_DIAGNOSE%""
if "%HY_VERBOSE%"=="ON" (
    echo [CMD] "%HY_CMAKE%" -DHUAYAN_ACTION=%HY_ACTION% -DHUAYAN_ROOT="%HY_ROOT%" -DHUAYAN_VERBOSE=%HY_VERBOSE% %HY_SCOPE_ARG% %HY_CONFIG_ARG% %HY_PLATFORM_ARG% %HY_PRESET_ARG% %HY_QT_ARG% %HY_JOBS_ARG% %HY_SDK_ROOT_ARG% %HY_CMAKE_SOURCE_ARG% %HY_NINJA_ARG% %HY_NINJA_SOURCE_ARG% %HY_DIAGNOSE_ARG% -P "%HY_SCRIPT%"
)
"%HY_CMAKE%" -DHUAYAN_ACTION=%HY_ACTION% -DHUAYAN_ROOT="%HY_ROOT%" -DHUAYAN_VERBOSE=%HY_VERBOSE% %HY_SCOPE_ARG% %HY_CONFIG_ARG% %HY_PLATFORM_ARG% %HY_PRESET_ARG% %HY_QT_ARG% %HY_JOBS_ARG% %HY_SDK_ROOT_ARG% %HY_CMAKE_SOURCE_ARG% %HY_NINJA_ARG% %HY_NINJA_SOURCE_ARG% %HY_DIAGNOSE_ARG% -P "%HY_SCRIPT%"
set "HY_RC=%ERRORLEVEL%"
goto :HY_EXIT

:HY_EXIT
chcp %HY_ORIG_CP% >nul 2>&1
endlocal & exit /b %HY_RC%

:qt_sdk_root_from_kit
set "_HY_KIT=%~1"
if not defined _HY_KIT exit /b 0
for %%I in ("%_HY_KIT%\..") do set "_HY_VERSION_DIR=%%~fI"
for %%I in ("!_HY_VERSION_DIR!\..") do set "HY_QT_SDK_ROOT=%%~fI"
exit /b 0

:qt_sdk_root_from_qt6_dir
set "_HY_QT6_DIR=%~1"
if not defined _HY_QT6_DIR exit /b 0
for %%I in ("%_HY_QT6_DIR%\..\..\..") do set "_HY_QT_KIT=%%~fI"
call :qt_sdk_root_from_kit "!_HY_QT_KIT!"
exit /b 0

:qt_sdk_root_from_qmake
set "_HY_QMAKE=%~1"
if not defined _HY_QMAKE exit /b 0
for /f "usebackq delims=" %%Q in (`"%_HY_QMAKE%" -query QT_INSTALL_PREFIX 2^>nul`) do if not defined HY_QT_SDK_ROOT (
    call :qt_sdk_root_from_kit "%%Q"
    if defined HY_QT_SDK_ROOT if not exist "!HY_QT_SDK_ROOT!\Tools" set "HY_QT_SDK_ROOT="
)
exit /b 0

:qt_sdk_root_from_qtpaths
set "_HY_QTPATHS=%~1"
if not defined _HY_QTPATHS exit /b 0
for /f "usebackq delims=" %%Q in (`"%_HY_QTPATHS%" --query QT_INSTALL_PREFIX 2^>nul`) do if not defined HY_QT_SDK_ROOT (
    call :qt_sdk_root_from_kit "%%Q"
    if defined HY_QT_SDK_ROOT if not exist "!HY_QT_SDK_ROOT!\Tools" set "HY_QT_SDK_ROOT="
)
exit /b 0

:usage
echo Huayan 统一构建入口
echo.
echo   build.cmd ^<command^> [options]
echo.
echo 命令：
echo   doctor    环境与工具链体检（Qt SDK / Qt Kit / 编译器 / CMake / Ninja / 依赖锁）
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
echo   --qt-prefix ^<path^>  Qt 6.8.3 Kit 前缀目录
echo   --jobs ^<n^>          并行编译任务数
echo   --verbose             输出详细命令
echo   --diagnose            诊断模式：单线程 + 详细命令 + 工具/阶段来源定位
echo.
echo 环境覆盖：
echo   HUAYAN_CMAKE          显式 CMake 可执行文件；优先于 Qt SDK Tools/CMake
echo   HUAYAN_NINJA          显式 Ninja 可执行文件；优先于 Qt SDK Tools/Ninja
echo.
echo 示例：
echo   build.cmd doctor
echo   build.cmd dev --scope desktop-core --config Debug
echo   build.cmd verify --scope full-platform --platform win-msvc
echo   build.cmd release --scope full-platform --config Release
goto :eof
__HUAYAN_POLYGLOT__
# ============================================================================
# Huayan 统一构建入口（POSIX Shell 分支；与上方 Windows Batch 共用同一文件）
# 唯一公开入口与构建链： build.cmd -> CMake Script Mode -> CMakePresets -> CMake/CTest/CPack
# ============================================================================
set -eu
HY_ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
usage() {
    cat <<'EOF_USAGE'
Huayan 统一构建入口

  ./build.cmd <command> [options]

命令：
  doctor    环境与工具链体检（Qt SDK / Qt Kit / 编译器 / CMake / Ninja / 依赖锁）
  dev       configure + build + 单元测试
  verify    dev + 边界/契约/集成测试 + install + install-smoke
  release   verify + package + 干净目录 smoke + manifest/SBOM/license/SHA-256
  clean     清理构建与安装目录
  help      显示本帮助

选项：
  --scope <name>      backend-local | designer | runtime-minimal |
                      desktop-core | gateway-dev | full-platform
  --config <name>     Debug | Release
  --platform <name>   win-msvc | win-mingw | linux-gcc
  --preset <name>     直接指定 CMakePresets 名称
  --qt-prefix <path>  Qt 6.8.3 Kit 前缀目录
  --jobs <n>          并行编译任务数
  --verbose           输出详细命令
  --diagnose          诊断模式：单线程 + 详细命令 + 工具/阶段来源定位

环境覆盖：
  HUAYAN_CMAKE        显式 CMake 可执行文件；优先于 Qt SDK Tools/CMake
  HUAYAN_NINJA        显式 Ninja 可执行文件；优先于 Qt SDK Tools/Ninja

示例：
  ./build.cmd doctor
  ./build.cmd dev --scope backend-local --config Debug
  ./build.cmd verify --scope full-platform --platform linux-gcc
  ./build.cmd release --scope full-platform --config Release
EOF_USAGE
}
qt_sdk_root_from_kit() {
    kit=${1%/}
    [ -n "$kit" ] || return 0
    version_dir=$(dirname -- "$kit")
    dirname -- "$version_dir"
}
qt_sdk_root_from_qt6_dir() {
    qt6_dir=${1%/}
    [ -n "$qt6_dir" ] || return 0
    kit=$(dirname -- "$(dirname -- "$(dirname -- "$qt6_dir")")")
    qt_sdk_root_from_kit "$kit"
}
qt_sdk_root_from_qmake() {
    tool=$1
    prefix=$("$tool" -query QT_INSTALL_PREFIX 2>/dev/null || true)
    [ -n "$prefix" ] || return 0
    qt_sdk_root_from_kit "$prefix"
}
qt_sdk_root_from_qtpaths() {
    tool=$1
    prefix=$("$tool" --query QT_INSTALL_PREFIX 2>/dev/null || true)
    [ -n "$prefix" ] || return 0
    qt_sdk_root_from_kit "$prefix"
}
HY_ACTION=${1:-help}
if [ $# -gt 0 ]; then shift; fi
case "$HY_ACTION" in
    -h|--help|help) usage; exit 0 ;;
    doctor|dev|verify|release|clean) ;;
    *) echo "[FAIL] 未知命令: $HY_ACTION" >&2; echo "" >&2; usage >&2; exit 2 ;;
esac
HY_SCOPE=
HY_CONFIG=
HY_PLATFORM=
HY_PRESET=
HY_QT_PREFIX=
HY_JOBS=
HY_VERBOSE=OFF
HY_DIAGNOSE=
need_value() {
    if [ "$2" -lt 2 ]; then echo "[FAIL] 选项 $1 缺少取值" >&2; exit 2; fi
}
while [ $# -gt 0 ]; do
    case "$1" in
        --scope)      need_value "$1" $#; HY_SCOPE=$2; shift 2 ;;
        --config)     need_value "$1" $#; HY_CONFIG=$2; shift 2 ;;
        --platform)   need_value "$1" $#; HY_PLATFORM=$2; shift 2 ;;
        --preset)     need_value "$1" $#; HY_PRESET=$2; shift 2 ;;
        --qt-prefix)  need_value "$1" $#; HY_QT_PREFIX=$2; shift 2 ;;
        --jobs)       need_value "$1" $#; HY_JOBS=$2; shift 2 ;;
        --verbose)    HY_VERBOSE=ON; shift ;;
        --diagnose)   HY_DIAGNOSE=ON; shift ;;
        *) echo "[FAIL] 未知选项: $1" >&2; echo "" >&2; usage >&2; exit 2 ;;
    esac
done

# Development Kit bootstrap：显式覆盖 > Qt SDK Tools > PATH/System fallback。
HY_QT_SDK_ROOT=
if [ -n "$HY_QT_PREFIX" ]; then
    HY_QT_SDK_ROOT=$(qt_sdk_root_from_kit "$HY_QT_PREFIX")
elif [ -n "${QTDIR:-}" ]; then
    HY_QT_SDK_ROOT=$(qt_sdk_root_from_kit "$QTDIR")
elif [ -n "${Qt6_DIR:-}" ]; then
    HY_QT_SDK_ROOT=$(qt_sdk_root_from_qt6_dir "$Qt6_DIR")
fi
if [ -z "$HY_QT_SDK_ROOT" ]; then
    for tool_name in qmake6 qmake; do
        if command -v "$tool_name" >/dev/null 2>&1; then
            candidate=$(qt_sdk_root_from_qmake "$(command -v "$tool_name")")
            if [ -n "$candidate" ] && [ -d "$candidate/Tools" ]; then
                HY_QT_SDK_ROOT=$candidate
                break
            fi
        fi
    done
fi
if [ -z "$HY_QT_SDK_ROOT" ]; then
    for tool_name in qtpaths6 qtpaths; do
        if command -v "$tool_name" >/dev/null 2>&1; then
            candidate=$(qt_sdk_root_from_qtpaths "$(command -v "$tool_name")")
            if [ -n "$candidate" ] && [ -d "$candidate/Tools" ]; then
                HY_QT_SDK_ROOT=$candidate
                break
            fi
        fi
    done
fi
if [ -z "$HY_QT_SDK_ROOT" ] && [ -d /opt/Qt/Tools ]; then
    HY_QT_SDK_ROOT=/opt/Qt
elif [ -z "$HY_QT_SDK_ROOT" ] && [ -n "${HOME:-}" ] && [ -d "$HOME/Qt/Tools" ]; then
    HY_QT_SDK_ROOT="$HOME/Qt"
fi

HY_CMAKE=
HY_CMAKE_SOURCE=
if [ -n "${HUAYAN_CMAKE:-}" ]; then
    if [ ! -x "$HUAYAN_CMAKE" ]; then
        echo "[FAIL] HUAYAN_CMAKE 指定的 CMake 不存在或不可执行: $HUAYAN_CMAKE" >&2
        exit 3
    fi
    HY_CMAKE=$HUAYAN_CMAKE
    HY_CMAKE_SOURCE="explicit"
elif [ -n "$HY_QT_SDK_ROOT" ] && [ -x "$HY_QT_SDK_ROOT/Tools/CMake_64/bin/cmake" ]; then
    HY_CMAKE="$HY_QT_SDK_ROOT/Tools/CMake_64/bin/cmake"
    HY_CMAKE_SOURCE="Qt SDK"
elif [ -n "$HY_QT_SDK_ROOT" ] && [ -x "$HY_QT_SDK_ROOT/Tools/CMake/bin/cmake" ]; then
    HY_CMAKE="$HY_QT_SDK_ROOT/Tools/CMake/bin/cmake"
    HY_CMAKE_SOURCE="Qt SDK"
elif command -v cmake >/dev/null 2>&1; then
    HY_CMAKE=$(command -v cmake)
    HY_CMAKE_SOURCE="PATH/System"
else
    for candidate in /usr/local/bin/cmake /usr/bin/cmake /opt/cmake/bin/cmake; do
        if [ -x "$candidate" ]; then HY_CMAKE=$candidate; HY_CMAKE_SOURCE="System fallback"; break; fi
    done
fi
if [ -z "$HY_CMAKE" ]; then
    echo "[FAIL] 未找到 CMake。优先检查 Qt SDK Tools/CMake；fallback 最低要求 CMake 3.22。" >&2
    exit 3
fi

HY_NINJA=
HY_NINJA_SOURCE=
if [ -n "${HUAYAN_NINJA:-}" ]; then
    if [ ! -x "$HUAYAN_NINJA" ]; then
        echo "[FAIL] HUAYAN_NINJA 指定的 Ninja 不存在或不可执行: $HUAYAN_NINJA" >&2
        exit 3
    fi
    HY_NINJA=$HUAYAN_NINJA
    HY_NINJA_SOURCE="explicit"
elif [ -n "$HY_QT_SDK_ROOT" ] && [ -x "$HY_QT_SDK_ROOT/Tools/Ninja/ninja" ]; then
    HY_NINJA="$HY_QT_SDK_ROOT/Tools/Ninja/ninja"
    HY_NINJA_SOURCE="Qt SDK"
elif command -v ninja >/dev/null 2>&1; then
    HY_NINJA=$(command -v ninja)
    HY_NINJA_SOURCE="PATH/System"
elif command -v ninja-build >/dev/null 2>&1; then
    HY_NINJA=$(command -v ninja-build)
    HY_NINJA_SOURCE="PATH/System"
fi
if [ -n "$HY_NINJA" ]; then
    PATH="$(dirname -- "$HY_NINJA"):$PATH"
    export PATH
fi

HY_SCRIPT="$HY_ROOT/cmake/scripts/HuayanBuild.cmake"
if [ ! -f "$HY_SCRIPT" ]; then echo "[FAIL] 缺少构建脚本: $HY_SCRIPT" >&2; exit 4; fi
set -- "-DHUAYAN_ACTION=$HY_ACTION" "-DHUAYAN_ROOT=$HY_ROOT" "-DHUAYAN_VERBOSE=$HY_VERBOSE" "-DHUAYAN_CMAKE_SOURCE=$HY_CMAKE_SOURCE"
if [ -n "$HY_SCOPE" ]; then set -- "$@" "-DHUAYAN_SCOPE=$HY_SCOPE"; fi
if [ -n "$HY_CONFIG" ]; then set -- "$@" "-DHUAYAN_CONFIG=$HY_CONFIG"; fi
if [ -n "$HY_PLATFORM" ]; then set -- "$@" "-DHUAYAN_PLATFORM=$HY_PLATFORM"; fi
if [ -n "$HY_PRESET" ]; then set -- "$@" "-DHUAYAN_PRESET=$HY_PRESET"; fi
if [ -n "$HY_QT_PREFIX" ]; then set -- "$@" "-DHUAYAN_QT_PREFIX=$HY_QT_PREFIX"; fi
if [ -n "$HY_JOBS" ]; then set -- "$@" "-DHUAYAN_JOBS=$HY_JOBS"; fi
if [ -n "$HY_QT_SDK_ROOT" ]; then set -- "$@" "-DHUAYAN_QT_SDK_ROOT_HINT=$HY_QT_SDK_ROOT"; fi
if [ -n "$HY_NINJA" ]; then set -- "$@" "-DHUAYAN_NINJA_PATH_HINT=$HY_NINJA"; fi
if [ -n "$HY_NINJA_SOURCE" ]; then set -- "$@" "-DHUAYAN_NINJA_SOURCE=$HY_NINJA_SOURCE"; fi
if [ -n "$HY_DIAGNOSE" ]; then set -- "$@" "-DHUAYAN_DIAGNOSE=$HY_DIAGNOSE"; fi
if [ "$HY_VERBOSE" = "ON" ]; then echo "[CMD] $HY_CMAKE $* -P $HY_SCRIPT"; fi
exec "$HY_CMAKE" "$@" -P "$HY_SCRIPT"
