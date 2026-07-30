# Huayan（华颜）

[![License](https://img.shields.io/badge/license-Apache%202.0-blue)](LICENSE)

> 面向工业现场与工程交付的开源模型驱动工业应用平台。

简体中文 | [English](README_EN.md)

---

## Huayan 是什么

Huayan 是模型驱动工业应用平台，不是普通 SCADA/HMI。平台以结构化工程模型为核心，支撑工业应用的设计、运行、服务集成和工程交付。完整口径以[产品定义](docs/zh-CN/02-产品定义/Huayan产品定义.md)、[产品边界](docs/zh-CN/02-产品定义/产品边界与非目标.md)和[能力地图](docs/zh-CN/02-产品定义/产品能力地图.md)为准。

## 产品组成

- Designer：工业应用工程 IDE，负责工程建模、画面与资产编排、绑定、动作、告警、历史、校验和发布。
- Runtime：装载并执行已发布工程，提供状态订阅、动作闭环、告警趋势、诊断和现场运行能力。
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
| `docs/` | 受控生命周期文档和迁移期文档入口 |
| `tools/` | 仓库治理、CI 和工程工具 |
| `tests/` | 测试套件和验证夹具 |
| `assets/` | 共享资源和设计资产 |

## 架构与文档入口

- [文档中心](docs/README.md)
- [中文目标文档体系（迁移中）](docs/zh-CN/README.md)
- [源码目录边界](src/README.md)
- [服务目录](services/README.md)
- [AI Agent 唯一根入口](AGENTS.md)

文档体系正在按 [Issue #932](https://github.com/skawu/huayan/issues/932) 从旧目录迁移到四语言受控结构。迁移期间，只有 `lifecycle_code: effective` 且登记为 `canonical` 的文档可以作为当前人类可读事实源；字段级事实优先以 `schemas/`、代码、CMake 和测试为准。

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

当前本地构建使用 CMake、Ninja、C++20 和 Qt 6.8.3。统一构建入口正在由 [Issue #931](https://github.com/skawu/huayan/issues/931) 建设；完成前使用仓库当前可用命令：

```bash
git clone --recursive https://github.com/skawu/huayan.git
cd huayan
cmake -B build -G Ninja -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3 -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## 应用入口

```bash
./build/bin/HuayanDesigner
./build/bin/HuayanRuntime --project <project-file.hy>
```

可执行文件和演示工程以当前构建配置和发布说明为准。

## 协作与治理

Huayan 使用 GitHub Issue 和 Pull Request 管理任务、评审、验证和合并。AI 工具可以参与研发，但必须从 [AGENTS.md](AGENTS.md) 进入，遵守 `.agents/` 规则、架构边界、验证要求和中文主体要求。

## 许可证

Huayan 以 [Apache License 2.0](LICENSE) 发布。
