# Huayan（华颜）

[![License](https://img.shields.io/badge/license-Apache%202.0-blue)](LICENSE)

> 面向工业现场与工程交付的模型驱动工业应用平台。

简体中文 | [English](README_EN.md)

---

## Huayan 是什么

Huayan 是面向工业现场与工程交付的模型驱动工业应用平台。

Huayan 采用组态方式构建工业应用的用户交互界面，并提供设计器（Designer）与运行时（Runtime）两种形态。Designer 面向工业应用的设计、配置、校验与发布准备，Runtime 面向已发布工业应用的加载、运行与现场交互。

Designer 与 Runtime 共享统一的模型、工程、发布和运行语义，共同构成工业应用从设计到运行的完整生命周期。

平台以结构化工程模型为核心，支撑工业应用的设计、运行、服务集成和工程交付。完整口径以[产品定义](docs/zh-CN/02-产品定义/Huayan产品定义.md)、[产品边界](docs/zh-CN/02-产品定义/产品边界与非目标.md)和[能力地图](docs/zh-CN/02-产品定义/产品能力地图.md)为准。

## 产品组成

- Designer：工业应用工程 IDE，负责工程建模、画面与资产编排、绑定、动作、告警、历史、校验和发布。
- Runtime：接纳并装载 RuntimePackage，执行其中的 RuntimeSnapshot，提供状态订阅、动作闭环、告警趋势、诊断和现场运行能力。
- 平台服务：围绕工程、资产、运行、协议适配、发布和治理提供受控服务能力。
- `schemas/`：跨模块、跨进程和工程文件的机器可读契约来源。

## 仓库结构

| 路径 | 作用 |
|---|---|
| `apps/` | 面向用户的应用入口和 UI 适配层 |
| `services/` | 服务进程入口、启动配置、API 暴露和生命周期装配 |
| `src/` | 可复用平台源码：领域、应用、运行时、网关、存储、协议和基础设施 |
| `schemas/` | 模块、服务、工具和部署适配器共享的机器契约 |
| `deploy/` | 部署与工程交付资产 |
| `docs/` | 受控生命周期文档与多语言入口 |
| `tools/` | 仓库治理、CI 和工程工具 |
| `tests/` | 测试套件和验证夹具 |
| `assets/` | 共享资源和设计资产 |

## 架构与文档入口

- [文档中心](docs/README.md)
- [中文正式文档体系](docs/zh-CN/README.md)
- [源码目录边界](src/README.md)
- [服务目录](services/README.md)
- [AI Agent 唯一根入口](AGENTS.md)

中文正式文档体系已切换为唯一当前人类可读事实源；只有 `lifecycle_code: effective` 且 `source_role: canonical` 的文档具有正式效力。字段级事实优先以 `schemas/`、代码、CMake 和测试为准；动态任务与验证证据进入 GitHub Issue/PR。

主要代码边界方向：

```text
schemas/*
  -> src/domain
  -> src/application
  -> src/runtime | src/gateways | src/storage
  -> services/hy-*
  -> apps/*
```

核心规则：

- `services/hy-*` 只做进程装配，不放领域行为。
- 可复用业务逻辑进入 `src` 的明确层级。
- 跨模块、跨服务契约进入 `schemas/`。
- Qt 代码只能位于 `apps/*` 或明确命名的 Qt 适配层。
- Qt 类型不得进入 `src/foundation`、`src/domain` 或 `src/application`。

## 从源码构建

构建以 [统一构建使用指南](docs/zh-CN/07-开发指南/统一构建使用指南.md) 为准。唯一构建链是
`build.cmd` / `build.sh` → CMake Script Mode → CMakePresets → CMake/CTest/CPack，
不依赖 Python、PowerShell 或任何第三方包管理器：

```bash
git clone --recursive https://github.com/skawu/huayan.git
cd huayan

# Windows
build.cmd doctor
build.cmd dev
build.cmd verify

# Linux / macOS
./build.sh doctor
./build.sh dev
./build.sh verify
```

两个入口是同一套 CMake 脚本的平台外壳，命令与选项完全一致。常用选项包括
`--scope`（backend-local / designer / runtime-minimal / desktop-core /
gateway-dev / full-platform）、`--config`、`--platform`，详见 `build.sh help`。

直接使用 CMakePresets 或裸 CMake/Ninja/CTest 仍然可行（Presets 是公开的，便于 IDE 集成
与问题定位）；入口脚本在其之上提供环境体检、分层测试、安装树与制品校验的编排。

## 当前开发与调试入口

```bash
./build/bin/HuayanDesigner
./build/bin/HuayanRuntime --project <project-file.hy>
```

`HuayanRuntime --project <project-file.hy>` 是当前代码存在的开发/兼容入口，用于实现验证和迁移，不代表生产 Runtime 获准直接装载 ProjectDocument。目标生产链固定为 `Release Baseline → RuntimeSnapshot → RuntimePackage → Admission / Activation`，生产 Runtime 只装载已接纳 RuntimePackage。

可执行文件和演示工程以当前构建配置和发布说明为准；当前实现状态由代码和测试判断，不得反向修改正式产品语义。

## 协作与治理

Huayan 使用 GitHub Issue 和 Pull Request 管理任务、评审、验证和合并。AI 工具可以参与研发，但必须从 [AGENTS.md](AGENTS.md) 进入，遵守 `.agents/` 规则、架构边界、验证要求和中文主体要求。

## 许可证

Huayan 以 [Apache License 2.0](LICENSE) 发布。
