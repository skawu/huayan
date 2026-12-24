#!/bin/sh
# ============================================================================
# Huayan 统一构建派发（唯一真相源 / single source of truth）
#
# 本脚本是 build.cmd 在 Windows 与 POSIX 两端共同调用的唯一派发逻辑：
#   解析命令与参数 -> 探测 Qt SDK / CMake / Ninja -> 以 CMake Script Mode
#   调用 cmake/scripts/HuayanBuild.cmake。
#
# 设计动机：早期 build.cmd 在文件内同时维护一份 Windows Batch 与一份 POSIX
# Shell 派发实现，两套逻辑长期易漂移、注释也各自为政。此处参照 Eclipse 4diac
# 的 compile.sh，把派发收敛为单一 POSIX 脚本；build.cmd 仅作为平台引导壳
# （Windows 设 UTF-8 控制台 + 定位 sh，POSIX 直接 exec 本脚本）。
#
# 平台差异只在"工具默认位置"上分支（Qt SDK / CMake 的系统兜底路径、可执行
# 文件后缀），其余逻辑完全共用——这正是单点真相的意义。
# ============================================================================

set -eu

exe="$0"
# die <rc> [msg...]：统一错误出口，保留原始退出码（2=用法错误 / 3=工具缺失 / 4=脚本缺失）。
# 先清掉 EXIT trap，避免重复打印；无 msg 时不输出（调用方已打印过 [FAIL]）。
die() {
    rc=$1; shift
    trap '' EXIT
    [ $# -gt 0 ] && echo "[FAIL] $*" >&2
    exit "$rc"
}
# 兜底：其余非零退出（如 set -e 触发的意外失败）统一补一行来源提示，但不改写退出码。
trap 'rc=$?; [ "$rc" = 0 ] || echo "### ${exe##*/}: Exiting due to error (rc=$rc)" >&2' EXIT

################################################################################
### platform detection
################################################################################

# 在 Git Bash / WSL / Cygwin 下 uname 返回 MINGW*/MSYS*/CYGWIN*；原生 Linux 返回
# Linux。Windows cmd 不会执行到这里（build.cmd 已代为引导到 sh）。
os="$(uname -s 2>/dev/null || echo unknown)"
case "$os" in
    MINGW*|MSYS*|CYGWIN*|Windows_NT) HY_OS=windows ;;
    Linux)                           HY_OS=linux ;;
    *)                               HY_OS=unknown ;;
esac

# 可执行文件后缀：Windows 为 .exe，其余为空。所有工具探测统一用它拼接。
if [ "$HY_OS" = "windows" ]; then EXE=.exe; else EXE=; fi

################################################################################
### repository root + safety guard
################################################################################

# 脚本位于 <root>/scripts/，故上溯一级即为仓库根。用 cd+pwd 取得绝对路径，
# 避免相对路径在子目录调用时被错误解析。
_script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
HY_ROOT=$(CDPATH= cd -- "$_script_dir/.." && pwd)

# 安全护栏：禁止在 build/ 或 builder/ 子目录内运行（历史事故：相对路径被错误回溯）。
_root_name=$(basename -- "$HY_ROOT")
case "$_root_name" in
    build|builder) die "build.cmd 必须位于仓库根目录，不能放在 $_root_name/ 子目录内。" ;;
esac

################################################################################
### usage
################################################################################

usage() {
    cat <<'EOF_USAGE'
Huayan 统一构建入口

  ./build.cmd <command> [options]

命令：
  doctor    环境与工具链体检（Qt SDK / Qt Kit / 编译器 / CMake / Ninja / 依赖锁）
  dev       configure + build + install + install-smoke（不含测试；测试见 build.cmd test）
  test      configure + build + 单元测试（默认 unit；可用 --label 指定 unit/contract/integration/boundary）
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
  --qt-prefix <path>  Qt 6.12.1 Kit 前缀目录
  --target <name>     dev 专用：仅增量编译当前 Scope 的指定产品目标，不安装、不测试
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

################################################################################
### Qt SDK root resolution（与历史实现一致，跨平台通用）
################################################################################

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

################################################################################
### command + argument parsing
################################################################################

HY_ACTION=${1:-help}
[ $# -gt 0 ] && shift

# help 单独处理：成功退出；其余动作先校验合法性。
case "$HY_ACTION" in
    -h|--help|help) usage; exit 0 ;;
esac
_valid=0
for _c in doctor dev test verify release clean; do
    [ "$HY_ACTION" = "$_c" ] && _valid=1
done
if [ "$_valid" -eq 0 ]; then
    echo "[FAIL] 未知命令: $HY_ACTION" >&2
    echo "" >&2
    usage >&2
    die 2
fi

HY_SCOPE=
HY_CONFIG=
HY_PLATFORM=
HY_PRESET=
HY_QT_PREFIX=
HY_JOBS=
HY_VERBOSE=OFF
HY_DIAGNOSE=
HY_TEST_LABEL=
HY_TARGET=

need_value() {
    # $@ 为剩余参数；若不足 2 个说明该选项缺少取值。
    if [ $# -lt 2 ]; then
        echo "[FAIL] 选项 $1 缺少取值" >&2
        die 2
    fi
}
while [ $# -gt 0 ]; do
    case "$1" in
        --scope)      need_value "$@"; HY_SCOPE=$2; shift 2 ;;
        --config)     need_value "$@"; HY_CONFIG=$2; shift 2 ;;
        --platform)   need_value "$@"; HY_PLATFORM=$2; shift 2 ;;
        --preset)     need_value "$@"; HY_PRESET=$2; shift 2 ;;
        --qt-prefix)  need_value "$@"; HY_QT_PREFIX=$2; shift 2 ;;
        --target)     need_value "$@"; [ -n "$2" ] || die 2 "--target 不得为空"; HY_TARGET=$2; shift 2 ;;
        --jobs)       need_value "$@"; HY_JOBS=$2; shift 2 ;;
        --verbose)    HY_VERBOSE=ON; shift ;;
        --diagnose)   HY_DIAGNOSE=ON; shift ;;
        --label)      need_value "$@"; HY_TEST_LABEL=$2; shift 2 ;;
        *) echo "[FAIL] 未知选项: $1" >&2; echo "" >&2; usage >&2; die 2 ;;
    esac
done

################################################################################
### Development Kit bootstrap：显式覆盖 > Qt SDK Tools > PATH/System fallback
################################################################################

HY_QT_SDK_ROOT=
if [ -n "${HY_QT_PREFIX:-}" ]; then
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
# 无 qmake/qtpaths 时的平台兜底默认位置。
if [ -z "$HY_QT_SDK_ROOT" ]; then
    if [ "$HY_OS" = "windows" ]; then
        if [ -d /c/Qt/Tools ]; then
            HY_QT_SDK_ROOT=/c/Qt
        elif [ -n "${USERPROFILE:-}" ] && [ -d "$USERPROFILE/Qt/Tools" ]; then
            HY_QT_SDK_ROOT="$USERPROFILE/Qt"
        fi
    elif [ "$HY_OS" = "linux" ]; then
        if [ -d /opt/Qt/Tools ]; then
            HY_QT_SDK_ROOT=/opt/Qt
        elif [ -n "${HOME:-}" ] && [ -d "$HOME/Qt/Tools" ]; then
            HY_QT_SDK_ROOT="$HOME/Qt"
        fi
    fi
fi

################################################################################
### CMake detection
################################################################################

HY_CMAKE=
HY_CMAKE_SOURCE=
if [ -n "${HUAYAN_CMAKE:-}" ]; then
    [ -x "$HUAYAN_CMAKE" ] || die 3 "HUAYAN_CMAKE 指定的 CMake 不存在或不可执行: $HUAYAN_CMAKE"
    HY_CMAKE=$HUAYAN_CMAKE
    HY_CMAKE_SOURCE="explicit"
elif [ -n "$HY_QT_SDK_ROOT" ] && [ -x "$HY_QT_SDK_ROOT/Tools/CMake_64/bin/cmake$EXE" ]; then
    HY_CMAKE="$HY_QT_SDK_ROOT/Tools/CMake_64/bin/cmake$EXE"
    HY_CMAKE_SOURCE="Qt SDK"
elif [ -n "$HY_QT_SDK_ROOT" ] && [ -x "$HY_QT_SDK_ROOT/Tools/CMake/bin/cmake$EXE" ]; then
    HY_CMAKE="$HY_QT_SDK_ROOT/Tools/CMake/bin/cmake$EXE"
    HY_CMAKE_SOURCE="Qt SDK"
elif command -v cmake >/dev/null 2>&1; then
    HY_CMAKE=$(command -v cmake)
    HY_CMAKE_SOURCE="PATH/System"
else
    # 系统兜底路径（按平台）。使用 POSIX 形式，Git Bash 可直接解析。
    if [ "$HY_OS" = "windows" ]; then
        for candidate in \
            "/c/Program Files/CMake/bin/cmake.exe" \
            "/c/Program Files (x86)/CMake/bin/cmake.exe" \
            "/c/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe" \
            "/c/Program Files/Microsoft Visual Studio/2022/Professional/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe" \
            "/c/Program Files/Microsoft Visual Studio/2022/Enterprise/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe" \
            "/c/Program Files/Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe" ; do
            [ -x "$candidate" ] && HY_CMAKE=$candidate && HY_CMAKE_SOURCE="System fallback" && break
        done
    else
        for candidate in /usr/local/bin/cmake /usr/bin/cmake /opt/cmake/bin/cmake; do
            [ -x "$candidate" ] && HY_CMAKE=$candidate && HY_CMAKE_SOURCE="System fallback" && break
        done
    fi
fi
[ -n "$HY_CMAKE" ] || die 3 "未找到 CMake。优先检查 Qt SDK Tools/CMake；fallback 最低要求 CMake 3.22。"

################################################################################
### Ninja detection
################################################################################

HY_NINJA=
HY_NINJA_SOURCE=
if [ -n "${HUAYAN_NINJA:-}" ]; then
    [ -x "$HUAYAN_NINJA" ] || die 3 "HUAYAN_NINJA 指定的 Ninja 不存在或不可执行: $HUAYAN_NINJA"
    HY_NINJA=$HUAYAN_NINJA
    HY_NINJA_SOURCE="explicit"
elif [ -n "$HY_QT_SDK_ROOT" ] && [ -x "$HY_QT_SDK_ROOT/Tools/Ninja/ninja$EXE" ]; then
    HY_NINJA="$HY_QT_SDK_ROOT/Tools/Ninja/ninja$EXE"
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

# Qt 工具 bin（qmllint 等源码门禁）注入：显式 Kit > QTDIR > Qt6_DIR > SDK 6.8 LTS 默认。
# 干净 PATH 下缺失 qmllint 会让 qml-lint 误报“未找到工具”，与 QML 源码无关。
HY_QT_BIN=
if [ -n "${HY_QT_PREFIX:-}" ] && [ -x "$HY_QT_PREFIX/bin/qmllint$EXE" ]; then
    HY_QT_BIN="$HY_QT_PREFIX/bin"
elif [ -n "${QTDIR:-}" ] && [ -x "$QTDIR/bin/qmllint$EXE" ]; then
    HY_QT_BIN="$QTDIR/bin"
elif [ -n "${Qt6_DIR:-}" ]; then
    _q6root=$(CDPATH= cd -- "$Qt6_DIR/../../.." 2>/dev/null && pwd)
    if [ -n "$_q6root" ] && [ -x "$_q6root/bin/qmllint$EXE" ]; then
        HY_QT_BIN="$_q6root/bin"
    fi
fi
if [ -z "$HY_QT_BIN" ] && [ -n "$HY_QT_SDK_ROOT" ]; then
    for _qb in \
        "$HY_QT_SDK_ROOT"/6.8*/msvc*/bin \
        "$HY_QT_SDK_ROOT"/6.8*/mingw*/bin \
        "$HY_QT_SDK_ROOT"/*/msvc*/bin \
        "$HY_QT_SDK_ROOT"/*/mingw*/bin \
        "$HY_QT_SDK_ROOT"/*/gcc_*/bin ; do
        if [ -x "$_qb/qmllint$EXE" ]; then HY_QT_BIN=$_qb; break; fi
    done
fi
if [ -n "$HY_QT_BIN" ]; then
    PATH="$(CDPATH= cd -- "$HY_QT_BIN" && pwd):$PATH"
    export PATH
fi

################################################################################
### invoke CMake Script Mode（唯一引擎；构建逻辑在 HuayanBuild.cmake）
################################################################################

HY_SCRIPT="$HY_ROOT/cmake/scripts/HuayanBuild.cmake"
[ -f "$HY_SCRIPT" ] || die 4 "缺少构建脚本: $HY_SCRIPT"

set -- "-DHUAYAN_ACTION=$HY_ACTION" "-DHUAYAN_ROOT=$HY_ROOT" "-DHUAYAN_VERBOSE=$HY_VERBOSE" "-DHUAYAN_CMAKE_SOURCE=$HY_CMAKE_SOURCE"
[ -n "$HY_SCOPE" ]          && set -- "$@" "-DHUAYAN_SCOPE=$HY_SCOPE"
[ -n "$HY_CONFIG" ]         && set -- "$@" "-DHUAYAN_CONFIG=$HY_CONFIG"
[ -n "$HY_PLATFORM" ]       && set -- "$@" "-DHUAYAN_PLATFORM=$HY_PLATFORM"
[ -n "$HY_PRESET" ]         && set -- "$@" "-DHUAYAN_PRESET=$HY_PRESET"
[ -n "$HY_QT_PREFIX" ]      && set -- "$@" "-DHUAYAN_QT_PREFIX=$HY_QT_PREFIX"
[ -n "$HY_TARGET" ]         && set -- "$@" "-DHUAYAN_TARGET=$HY_TARGET"
[ -n "$HY_JOBS" ]           && set -- "$@" "-DHUAYAN_JOBS=$HY_JOBS"
[ -n "$HY_QT_SDK_ROOT" ]    && set -- "$@" "-DHUAYAN_QT_SDK_ROOT_HINT=$HY_QT_SDK_ROOT"
[ -n "$HY_NINJA" ]          && set -- "$@" "-DHUAYAN_NINJA_PATH_HINT=$HY_NINJA"
[ -n "$HY_NINJA_SOURCE" ]   && set -- "$@" "-DHUAYAN_NINJA_SOURCE=$HY_NINJA_SOURCE"
[ -n "$HY_DIAGNOSE" ]       && set -- "$@" "-DHUAYAN_DIAGNOSE=$HY_DIAGNOSE"
[ -n "$HY_TEST_LABEL" ]     && set -- "$@" "-DHUAYAN_TEST_LABEL=$HY_TEST_LABEL"

[ "$HY_VERBOSE" = "ON" ] && echo "[CMD] $HY_CMAKE $* -P $HY_SCRIPT"
exec "$HY_CMAKE" "$@" -P "$HY_SCRIPT"
