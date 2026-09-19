#!/bin/bash

# Huayan Launcher
# 支持 Designer 与 Runtime 两种产品形态

set -e

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# 默认参数
MODE=""
PROJECT_FILE=""
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
INSTALL_DIR="$SCRIPT_DIR/bin"

# 显示帮助信息
show_help() {
    echo -e "${BLUE}Huayan 启动器${NC}"
    echo ""
    echo "用法: $0 [选项]"
    echo ""
    echo "选项:"
    echo "  -d, --designer     启动 Designer"
    echo "  -r, --runtime      启动 Runtime"
    echo "  -p, --project FILE 指定 Huayan 工程文件"
    echo "  -i, --install DIR  指定安装目录 (默认: $INSTALL_DIR)"
    echo "  -h, --help         显示此帮助信息"
    echo ""
    echo "示例:"
    echo "  $0 --designer                    # 启动 Designer"
    echo "  $0 --runtime --project myproj.hy # 启动 Runtime 并加载工程"
    echo "  $0 --runtime                     # 启动 Runtime（交互式选择工程）"
}

# 解析命令行参数
while [[ $# -gt 0 ]]; do
    case $1 in
        -d|--designer)
            MODE="designer"
            shift
            ;;
        -r|--runtime)
            MODE="runtime"
            shift
            ;;
        -p|--project)
            PROJECT_FILE="$2"
            shift 2
            ;;
        -i|--install)
            INSTALL_DIR="$2"
            shift 2
            ;;
        -h|--help)
            show_help
            exit 0
            ;;
        *)
            echo -e "${RED}未知选项: $1${NC}"
            show_help
            exit 1
            ;;
    esac
done

# 检查安装目录
if [ ! -d "$INSTALL_DIR" ]; then
    echo -e "${RED}错误: 安装目录不存在: $INSTALL_DIR${NC}"
    exit 1
fi

# 设置环境变量
export LD_LIBRARY_PATH="$INSTALL_DIR/lib:$LD_LIBRARY_PATH"
export QML_IMPORT_PATH="$INSTALL_DIR/qml:$QML_IMPORT_PATH"
export QML2_IMPORT_PATH="$INSTALL_DIR/qml:$QML2_IMPORT_PATH"
export QT_PLUGIN_PATH="$INSTALL_DIR/plugins:$QT_PLUGIN_PATH"

echo -e "${GREEN}Huayan 启动器${NC}"
echo "安装目录: $INSTALL_DIR"
echo ""

# 如果没有指定模式，让用户选择
if [ -z "$MODE" ]; then
    echo "请选择启动模式:"
    echo "1) Designer - 设计、配置和校验工业应用"
    echo "2) Runtime  - 加载并运行已发布的工业应用"
    echo ""
    read -p "请输入选择 (1 或 2): " choice
    
    case $choice in
        1)
            MODE="designer"
            ;;
        2)
            MODE="runtime"
            ;;
        *)
            echo -e "${RED}无效选择${NC}"
            exit 1
            ;;
    esac
fi

# 根据模式启动相应应用
case $MODE in
    designer)
        echo -e "${BLUE}启动 Huayan Designer...${NC}"
        
        DESIGNER_EXE="$INSTALL_DIR/HuayanDesigner"
        if [ -f "$DESIGNER_EXE" ]; then
            echo "启动 Designer: $DESIGNER_EXE"
            "$DESIGNER_EXE" "$@" &
            DESIGNER_PID=$!
            echo "Designer PID: $DESIGNER_PID"
            wait $DESIGNER_PID
        else
            echo -e "${RED}错误: 找不到 Huayan Designer 可执行文件: $DESIGNER_EXE${NC}"
            exit 1
        fi
        ;;
        
    runtime)
        echo -e "${BLUE}启动 Huayan Runtime...${NC}"
        
        # 如果指定了工程文件，检查其存在性
        if [ -n "$PROJECT_FILE" ]; then
            if [ ! -f "$PROJECT_FILE" ]; then
                echo -e "${RED}错误: 工程文件不存在: $PROJECT_FILE${NC}"
                exit 1
            fi
            echo "加载工程文件: $PROJECT_FILE"
        else
            # 交互式选择工程文件。*.hy 是当前标准入口；旧扩展仅保留兼容发现。
            echo "请选择要加载的 Huayan 工程文件:"
            PROJECTS=($(find . \( -name "*.hy" -o -name "*.hyproj" -o -name "*.hyruntime" \) -type f 2>/dev/null))
            
            if [ ${#PROJECTS[@]} -eq 0 ]; then
                echo -e "${YELLOW}未找到工程文件，启动空 Runtime${NC}"
            else
                echo "找到以下工程文件:"
                for i in "${!PROJECTS[@]}"; do
                    echo "$((i+1))) ${PROJECTS[$i]}"
                done
                echo "$((${#PROJECTS[@]}+1))) 不加载工程文件"
                echo ""
                read -p "请选择 (1-${#PROJECTS[@]}+1): " proj_choice
                
                if [ "$proj_choice" -ge 1 ] && [ "$proj_choice" -le ${#PROJECTS[@]} ]; then
                    PROJECT_FILE="${PROJECTS[$((proj_choice-1))]}"
                    echo "选择工程: $PROJECT_FILE"
                fi
            fi
        fi
        
        RUNTIME_EXE="$INSTALL_DIR/HuayanRuntime"
        if [ -f "$RUNTIME_EXE" ]; then
            RUNTIME_ARGS=()
            if [ -n "$PROJECT_FILE" ]; then
                RUNTIME_ARGS+=("--project" "$PROJECT_FILE")
            fi
            
            echo "启动 Runtime: $RUNTIME_EXE"
            "$RUNTIME_EXE" "${RUNTIME_ARGS[@]}" "$@" &
            RUNTIME_PID=$!
            echo "Runtime PID: $RUNTIME_PID"
            wait $RUNTIME_PID
        else
            echo -e "${RED}错误: 找不到 Huayan Runtime 可执行文件: $RUNTIME_EXE${NC}"
            exit 1
        fi
        ;;
        
    *)
        echo -e "${RED}未知模式: $MODE${NC}"
        exit 1
        ;;
esac

echo -e "${GREEN}程序已退出${NC}"
