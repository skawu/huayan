> Status: canonical-draft
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation
> Language: CN
> Pair: docs/03-architecture/deployment/single-process-deployment_EN.md

# 单进程部署指南

本文档介绍如何从源码构建并运行华颜 Runtime 单进程模式。这是 V0.1 默认部署方式，适用于本地验证、演示和小型单站项目。

## 1. 前置条件

| 依赖 | 最低版本 | 说明 |
|------|----------|------|
| Qt | 6.8.3 | Qt Core, Quick, QuickControls2, QuickTemplates2, QuickLayouts, QuickDialogs2, Network, Sql |
| CMake | 3.27 | 构建系统 |
| Ninja | 1.10 | 构建工具（推荐） |
| C++ 编译器 | GCC 11+ / Clang 14+ | 支持 C++20 |
| Git | 2.30+ | 代码管理 |

系统依赖安装示例（Ubuntu 22.04）：

```bash
# 安装 Qt 6.8.3（通过在线安装器或包管理器）
# 安装构建工具
sudo apt install cmake ninja-build build-essential git
```

## 2. 从源码构建

```bash
# 克隆仓库
git clone --recursive https://github.com/skawu/huayan.git
cd huayan

# 配置 CMake（Release 模式）
cmake -B build -G Ninja \
    -DCMAKE_PREFIX_PATH=/opt/Qt/6.8.3/gcc_64 \
    -DCMAKE_BUILD_TYPE=Release

# 编译
cmake --build build --parallel

# 运行测试
ctest --test-dir build --output-on-failure
```

构建产物路径：
- Runtime 可执行文件：`build/bin/SCADARuntime`
- 共享库：`build/lib/libHuayanShared.so`

### 2.1 Debug 构建

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Debug 模式包含断言和详细日志，适合开发调试。

## 3. 运行 Runtime

```bash
# 运行最小演示项目
./build/bin/SCADARuntime --project examples/runtime-minimal/minimal-demo.hy

# 运行 V0.1 验证项目
./build/bin/SCADARuntime --project examples/v0.1/minimal-runtime-project/minimal-runtime-project.hy
```

## 4. 环境变量参考

| 变量 | 默认值 | 说明 |
|------|--------|------|
| `QT_QPA_PLATFORM` | (自动) | Qt 图形平台（xcb, wayland, offscreen） |
| `QT_LOGGING_RULES` | (无) | Qt 日志规则控制 |
| `HUAYAN_DATA_DIR` | `./data` | 数据文件目录 |
| `HUAYAN_LOG_DIR` | `./logs` | 日志文件目录 |
| `HUAYAN_CONFIG_DIR` | `./config` | 配置文件目录 |

## 5. 目录布局

单进程部署推荐的目录结构：

```
huayan/
├── build/                        # 构建目录
│   ├── bin/
│   │   └── SCADARuntime          # Runtime 可执行文件
│   └── lib/
│       └── libHuayanShared.so    # 共享库
├── examples/                     # 示例项目
├── data/                         # 运行时数据
│   └── <project>/                # 项目数据
│       ├── tags/                 # Tag 数据
│       └── events/               # 事件历史
├── logs/                         # 日志输出
│   └── runtime.log
├── config/                       # 运行时配置
│   └── runtime.ini               # Runtime 配置文件
└── projects/                     # .hy 工程文件
    └── my-project.hy
```

## 6. 验证部署

使用统一验证脚本确认部署正确：

```bash
python tools/validation/validate_v0_1.py --build-dir build
```

## 7. 已知限制

- 单进程模式不支持跨机器部署
- 数据持久化依赖 JSON 文件（无外部数据库）
- MQTT 通信仅在进程中通过接口调用，实际网络 MQTT 需切换到分离模式
- 不支持多实例水平扩展
