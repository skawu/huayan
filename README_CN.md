# 华颜 SCADA 系统

Huayan 是一个基于 Qt 6.8 LTS 的 SCADA 项目，当前采用 Designer / Runtime 分离架构。

## 当前活动架构

- 顶层构建入口：`CMakeLists.txt`
- 共享库：`shared/`
- Designer 可执行目标：`designer/`
- Runtime 可执行目标：`runtime/`
- 当前活动 Designer 壳层：`src/designer_shell.qml`
- 当前活动 Runtime 壳层：`runtime/runtime_shell.qml`
- Runtime 页面装配层：`runtime/RuntimeProjectScene.qml`
- 共享工程 schema：`schemas/`

## 仓库结构

```text
huayan/
├── CMakeLists.txt
├── designer/
│   ├── CMakeLists.txt
│   └── src/designer_entry.cpp
├── runtime/
│   ├── CMakeLists.txt
│   ├── src/main.cpp
│   ├── runtime_shell.qml
│   └── RuntimeProjectScene.qml
├── shared/
│   ├── core/services/
│   ├── core/project/
│   ├── core/widgets/
│   └── resources/
├── src/designer_shell.qml
├── qml/plugins/
├── schemas/
├── docs/architecture/
├── docs/schema/
├── examples/
└── tests/qml/
```

## 当前能力

- 共享工程模型与 JSON 文件读写
- 控件元数据注册表与控件工厂
- 基于 `pages[].items[]` 的 Runtime 页面装配
- 最小 Runtime 绑定：`tag -> property`
- 最小 Runtime 动作：`writeTag`、`setProperty`、`switchPage`
- Designer 的保存/打开链路已对齐到共享工程模型

## 构建

项目配置与构建通过当前活动的顶层 CMake 入口驱动。

```bash
./build.sh
```

在本仓库工作流中，构建与运行由使用者手动执行。

## 文档

- 文档导航：`docs/documentation-map.md`
- 架构审计：`docs/architecture/current-state-audit.md`
- 最终架构状态：`docs/architecture/final-state-summary.md`
- 遗留代码退休说明：`docs/architecture/legacy-code-retirement.md`
- 工程 schema：`docs/schema/project-schema.md`
- 页面 schema：`docs/schema/page-schema.md`

## 工具脚本

- 当前构建辅助脚本：`build.sh`
- 当前 Windows 构建脚本：`build.bat`
- 当前启动器：`scada_launcher.sh`
- 当前环境配置脚本：`setup_env.sh`

## 当前状态

旧的单体入口、已提交的生成产物、仍然依赖旧 `src/core` 的 C++ 示例/测试脚手架、已经脱离活动链路的 shared 遗留模块，以及过时的重构/验收脚本，已经从当前活动仓库路径中退休。
