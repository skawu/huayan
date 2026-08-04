#!/bin/sh
# ============================================================================
# Huayan 统一构建入口（POSIX Shell）
#
# 唯一构建链： build.sh -> CMake Script Mode -> CMakePresets -> CMake/CTest/CPack
# 本入口不依赖 Python、Bash 特性或任何第三方包管理器，仅使用 POSIX sh。
#
# 用法：
#   ./build.sh doctor  [选项]     环境与工具链体检
#   ./build.sh dev     [选项]     configure + build + 单元测试
#   ./build.sh verify  [选项]     dev + 边界/契约/集成测试 + install-smoke
#   ./build.sh release [选项]     verify + install + package + 制品校验与报告
#   ./build.sh clean   [选项]     清理构建与安装目录
#   ./build.sh help                显示帮助
# ============================================================================

set -eu

HY_ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)

usage() {
    cat <<'EOF'
Huayan 统一构建入口

  ./build.sh <command> [options]

命令：
  doctor    环境与工具链体检（Qt Kit / 编译器 / CMake / Ninja / 依赖锁）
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
  --qt-prefix <path>  Qt 6.8.3 前缀目录
  --jobs <n>          并行编译任务数
  --verbose           输出详细命令

示例：
  ./build.sh doctor
  ./build.sh dev --scope backend-local --config Debug
  ./build.sh verify --scope full-platform --platform linux-gcc
  ./build.sh release --scope full-platform --config Release
EOF
}

# ── 1. 读取动作 ──────────────────────────────────────────────────────────────
HY_ACTION=${1:-help}
if [ $# -gt 0 ]; then shift; fi

case "$HY_ACTION" in
    -h|--help|help)
        usage
        exit 0
        ;;
    doctor|dev|verify|release|clean)
        ;;
    *)
        echo "[FAIL] 未知命令: $HY_ACTION" >&2
        echo "" >&2
        usage >&2
        exit 2
        ;;
esac

# ── 2. 解析选项 ──────────────────────────────────────────────────────────────
HY_SCOPE=
HY_CONFIG=
HY_PLATFORM=
HY_PRESET=
HY_QT_PREFIX=
HY_JOBS=
HY_VERBOSE=OFF

need_value() {
    if [ "$2" -lt 2 ]; then
        echo "[FAIL] 选项 $1 缺少取值" >&2
        exit 2
    fi
}

while [ $# -gt 0 ]; do
    case "$1" in
        --scope)      need_value "$1" $#; HY_SCOPE=$2;     shift 2 ;;
        --config)     need_value "$1" $#; HY_CONFIG=$2;    shift 2 ;;
        --platform)   need_value "$1" $#; HY_PLATFORM=$2;  shift 2 ;;
        --preset)     need_value "$1" $#; HY_PRESET=$2;    shift 2 ;;
        --qt-prefix)  need_value "$1" $#; HY_QT_PREFIX=$2; shift 2 ;;
        --jobs)       need_value "$1" $#; HY_JOBS=$2;      shift 2 ;;
        --verbose)    HY_VERBOSE=ON; shift ;;
        *)
            echo "[FAIL] 未知选项: $1" >&2
            echo "" >&2
            usage >&2
            exit 2
            ;;
    esac
done

# ── 3. 定位 CMake ────────────────────────────────────────────────────────────
HY_CMAKE=
if command -v cmake >/dev/null 2>&1; then
    HY_CMAKE=cmake
else
    for candidate in /usr/local/bin/cmake /usr/bin/cmake /opt/cmake/bin/cmake; do
        if [ -x "$candidate" ]; then
            HY_CMAKE=$candidate
            break
        fi
    done
fi

if [ -z "$HY_CMAKE" ]; then
    echo "[FAIL] 未找到 cmake。请安装 CMake 3.25 或更高版本并加入 PATH。" >&2
    echo "       下载： https://cmake.org/download/" >&2
    exit 3
fi

# ── 4. 转交 CMake Script Mode ────────────────────────────────────────────────
HY_SCRIPT="$HY_ROOT/cmake/scripts/HuayanBuild.cmake"
if [ ! -f "$HY_SCRIPT" ]; then
    echo "[FAIL] 缺少构建脚本: $HY_SCRIPT" >&2
    exit 4
fi

set -- \
    "-DHUAYAN_ACTION=$HY_ACTION" \
    "-DHUAYAN_ROOT=$HY_ROOT" \
    "-DHUAYAN_VERBOSE=$HY_VERBOSE"

if [ -n "$HY_SCOPE" ];     then set -- "$@" "-DHUAYAN_SCOPE=$HY_SCOPE";         fi
if [ -n "$HY_CONFIG" ];    then set -- "$@" "-DHUAYAN_CONFIG=$HY_CONFIG";       fi
if [ -n "$HY_PLATFORM" ];  then set -- "$@" "-DHUAYAN_PLATFORM=$HY_PLATFORM";   fi
if [ -n "$HY_PRESET" ];    then set -- "$@" "-DHUAYAN_PRESET=$HY_PRESET";       fi
if [ -n "$HY_QT_PREFIX" ]; then set -- "$@" "-DHUAYAN_QT_PREFIX=$HY_QT_PREFIX"; fi
if [ -n "$HY_JOBS" ];      then set -- "$@" "-DHUAYAN_JOBS=$HY_JOBS";           fi

if [ "$HY_VERBOSE" = "ON" ]; then
    echo "[CMD] $HY_CMAKE $* -P $HY_SCRIPT"
fi

exec "$HY_CMAKE" "$@" -P "$HY_SCRIPT"
