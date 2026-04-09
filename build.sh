#!/bin/bash

# Huayan SCADA 顶层构建脚本
# 正式构建入口是顶层 CMake；此脚本仅用于开发期快捷构建与安装。

set -e

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

BUILD_TYPE="Release"
CLEAN_BUILD=false
BUILD_ALL=false
BUILD_DESIGNER=false
BUILD_RUNTIME=false
BUILD_SHARED=false
VERBOSE=false

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$PROJECT_ROOT/build"
INSTALL_DIR="$PROJECT_ROOT/build/install"
LOG_FILE="$PROJECT_ROOT/build.log"

show_help() {
    echo -e "${BLUE}Huayan SCADA 构建脚本${NC}"
    echo ""
    echo "用法: $0 [选项]"
    echo ""
    echo "构建选项:"
    echo "  --all              构建全部目标（默认）"
    echo "  --designer         只构建设计器"
    echo "  --runtime          只构建运行时"
    echo "  --shared           只构建共享库"
    echo "  --clean            清理构建目录"
    echo ""
    echo "配置选项:"
    echo "  --debug            Debug 构建"
    echo "  --release          Release 构建（默认）"
    echo "  --verbose          输出详细构建信息"
    echo "  --install-dir DIR  指定安装目录（默认: $INSTALL_DIR）"
    echo ""
    echo "其他选项:"
    echo "  -h, --help         显示帮助"
    echo "  --version          显示版本信息"
}

show_version() {
    echo "Huayan SCADA build helper"
    echo "正式产品入口: 顶层 CMake -> SCADADesigner / SCADARuntime"
}

log_info() {
    echo -e "${GREEN}[INFO]${NC} $1" | tee -a "$LOG_FILE"
}

log_warn() {
    echo -e "${YELLOW}[WARN]${NC} $1" | tee -a "$LOG_FILE"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1" | tee -a "$LOG_FILE"
}

check_qt_environment() {
    log_info "检查 Qt 环境..."

    if [ -z "$QTDIR" ]; then
        log_error "QTDIR 环境变量未设置"
        log_info "请先执行: source setup_env.sh"
        exit 1
    fi

    if [ ! -d "$QTDIR" ]; then
        log_error "Qt 目录不存在: $QTDIR"
        exit 1
    fi

    log_info "Qt 环境检查通过: $QTDIR"
}

check_dependencies() {
    log_info "检查构建依赖..."

    local cmake_path=""
    if [ -f "$QTDIR/bin/cmake" ]; then
        cmake_path="$QTDIR/bin/cmake"
        log_info "使用 Qt 自带 CMake: $cmake_path"
    elif command -v cmake &> /dev/null; then
        cmake_path="cmake"
        log_warn "使用系统 CMake，建议优先使用 Qt 自带版本"
    else
        log_error "未找到 CMake"
        exit 1
    fi

    if ! command -v g++ &> /dev/null && ! command -v clang++ &> /dev/null; then
        log_error "未找到可用的 C++ 编译器"
        exit 1
    fi

    log_info "依赖检查通过"
    echo "CMake 路径: $cmake_path"
}

clean_build() {
    log_info "清理构建目录..."
    rm -rf "$BUILD_DIR"
    rm -rf "$INSTALL_DIR"
    mkdir -p "$BUILD_DIR" "$INSTALL_DIR"
    log_info "清理完成"
}

configure_top_level() {
    log_info "配置顶层 CMake..."

    mkdir -p "$BUILD_DIR"
    cd "$BUILD_DIR"

    local cmake_cmd="${QTDIR}/bin/cmake"
    if [ ! -f "$cmake_cmd" ]; then
        cmake_cmd="cmake"
    fi

    "$cmake_cmd" "$PROJECT_ROOT" \
        -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
        -DCMAKE_INSTALL_PREFIX="$INSTALL_DIR" \
        -DCMAKE_PREFIX_PATH="$QTDIR" \
        ${VERBOSE:+-DCMAKE_VERBOSE_MAKEFILE=ON}
}

build_target() {
    local target_name="$1"
    log_info "构建目标: $target_name"

    cd "$BUILD_DIR"

    local cmake_cmd="${QTDIR}/bin/cmake"
    if [ ! -f "$cmake_cmd" ]; then
        cmake_cmd="cmake"
    fi

    "$cmake_cmd" --build . --target "$target_name" ${VERBOSE:+--verbose}
}

install_targets() {
    log_info "安装构建产物..."

    cd "$BUILD_DIR"

    local cmake_cmd="${QTDIR}/bin/cmake"
    if [ ! -f "$cmake_cmd" ]; then
        cmake_cmd="cmake"
    fi

    "$cmake_cmd" --install .
}

while [[ $# -gt 0 ]]; do
    case $1 in
        --all)
            BUILD_ALL=true
            shift
            ;;
        --designer)
            BUILD_DESIGNER=true
            shift
            ;;
        --runtime)
            BUILD_RUNTIME=true
            shift
            ;;
        --shared)
            BUILD_SHARED=true
            shift
            ;;
        --clean)
            CLEAN_BUILD=true
            shift
            ;;
        --debug)
            BUILD_TYPE="Debug"
            shift
            ;;
        --release)
            BUILD_TYPE="Release"
            shift
            ;;
        --verbose)
            VERBOSE=true
            shift
            ;;
        --install-dir)
            INSTALL_DIR="$2"
            shift 2
            ;;
        -h|--help)
            show_help
            exit 0
            ;;
        --version)
            show_version
            exit 0
            ;;
        *)
            log_error "未知选项: $1"
            show_help
            exit 1
            ;;
    esac
done

if [ "$BUILD_ALL" = false ] && [ "$BUILD_DESIGNER" = false ] && [ "$BUILD_RUNTIME" = false ] && [ "$BUILD_SHARED" = false ]; then
    BUILD_ALL=true
fi

echo -e "${BLUE}========================================${NC}"
echo -e "${BLUE}Huayan SCADA 构建开始${NC}"
echo -e "${BLUE}========================================${NC}"
echo "构建类型: $BUILD_TYPE"
echo "安装目录: $INSTALL_DIR"
echo "日志文件: $LOG_FILE"
echo -e "${BLUE}========================================${NC}"

echo "构建开始时间: $(date)" > "$LOG_FILE"

check_qt_environment
check_dependencies

if [ "$CLEAN_BUILD" = true ]; then
    clean_build
fi

mkdir -p "$BUILD_DIR" "$INSTALL_DIR"

configure_top_level

if [ "$BUILD_ALL" = true ] || [ "$BUILD_SHARED" = true ]; then
    build_target "HuayanShared"
fi

if [ "$BUILD_ALL" = true ] || [ "$BUILD_DESIGNER" = true ]; then
    build_target "SCADADesigner"
fi

if [ "$BUILD_ALL" = true ] || [ "$BUILD_RUNTIME" = true ]; then
    build_target "SCADARuntime"
fi

install_targets

echo -e "${BLUE}========================================${NC}"
log_info "构建完成"
echo "安装位置: $INSTALL_DIR"
echo -e "${BLUE}========================================${NC}"

echo "构建结束时间: $(date)" >> "$LOG_FILE"
