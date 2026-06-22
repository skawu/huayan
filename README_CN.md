# Huayan（华颜）

[![License](https://img.shields.io/badge/license-Apache%202.0-blue)](LICENSE)

> 面向工业现场与工程交付的开源模型驱动工业应用平台。

[English](README.md) | 简体中文

---

## Huayan 是什么

Huayan 是一个模型驱动工业应用平台。它以结构化工程模型为核心，用于支撑工业应用的设计、运行、服务集成和工程交付。

Huayan 不是单纯的 SCADA 项目。SCADA/HMI 是 Huayan 可以承载的一种运行展示、监控交互和工程交付形态，而不是项目的上位定义。

## 当前重点

当前仓库重点是平台技术架构和工程治理：

- `HuayanDesigner`：工程设计侧 Qt/QML 应用入口。
- `HuayanRuntime`：运行展示侧 Qt/QML 应用入口。
- `services/hy-*`：服务入口、进程装配、配置和生命周期。
- `src`：可复用平台源码和业务边界。
- `schemas`：跨模块、跨服务、跨工具的契约。
- `deploy`：部署和交付资产。

第一阶段架构纵切样板已经覆盖：

- Tag
- Project
- RuntimeSession
- Gateway
- Storage
- Alarm

## 仓库结构

| 路径 | 作用 |
|---|---|
| `apps/` | 面向用户的应用入口和 UI adapter。 |
| `services/` | 进程入口、服务启动、配置、API 和生命周期装配。 |
| `src/` | 可复用平台源码：domain、application ports、runtime、gateways、storage、protocols、infrastructure adapters。 |
| `schemas/` | 模块、服务、工具、部署适配器之间共享的公共契约。 |
| `deploy/` | 部署和工程交付资产。 |
| `docs/` | 产品、架构、研发、AI 治理和发布文档。 |
| `tools/` | 仓库治理、CI 和工程工具。 |
| `tests/` | 测试和验证用例。 |
| `assets/` | 共享资源和设计资产。 |

## 架构入口

处理架构任务时，优先阅读：

- `docs/architecture/technical-architecture.md`
- `docs/architecture/boundary-index.md`
- `AGENTS.md`
- `src/README.md`
- `services/README.md`

主要边界方向：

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
- 可复用业务逻辑放在 `src`。
- 跨服务契约放在 `schemas`。
- Qt 代码只能在 `apps/*` 或明确命名的 Qt adapter 中。
- Qt 类型不能进入 `src/domain` 或 `src/application`。
- 新纵切应先定义 `schemas/*` 契约，再进入对应的 `src` 边界。

## 从源码构建

当前尚未发布预构建二进制。典型本地构建依赖 CMake 和 Qt 6.8 LTS：

```bash
git clone --recursive https://github.com/skawu/huayan.git
cd huayan
cmake -B build -G Ninja -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.x -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

架构边界或服务骨架验证可使用具体 Issue / PR 中给出的 CMake 选项。

## 应用入口

```bash
./build/bin/HuayanDesigner
./build/bin/HuayanRuntime --project <project-file.hy>
```

演示工程路径以当前维护的 `examples/` 和发布说明为准。

## 开发状态

Huayan 处于活跃开发阶段。当前仓库已经完成根目录治理、技术架构骨架和第一阶段架构纵切样板。部分历史模块和实验服务仍保留在仓库中，后续应通过明确 Issue 和 PR 逐步迁移，不应直接当作稳定产品能力使用。

当前工作状态以 GitHub Issues 和 PRs 为准。计划中的 adapter、协议、服务或部署能力，只有在对应实现合并并有验证记录后，才应视为稳定能力。

## AI 辅助工作流

Huayan 使用 AI 辅助研发，但必须遵守仓库治理规则。

AI Agent 接手任务必须从以下入口开始：

- `AGENTS.md`
- `.agents/README.md`
- `.agents/rules/`
- `docs/05-ai-project-os/`

人工贡献者建议先阅读：

- `docs/04-development/`
- `docs/architecture/`
- 当前 GitHub Issue。

## 许可证

Huayan 以 [Apache License 2.0](LICENSE) 发布。
