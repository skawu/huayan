# Huayan（华颜）

[![License](https://img.shields.io/badge/license-Apache%202.0-blue)](LICENSE)

> 面向工业现场与工程交付的开源模型驱动工业应用平台。

[English](README.md) | 简体中文

---

## Huayan 是什么

Huayan 是一个模型驱动工业应用平台。它以结构化工程模型为核心，用于支撑工业应用的设计、运行、服务集成和工程交付。

## 仓库结构

| 路径 | 作用 |
|---|---|
| `apps/` | 面向用户的应用入口和 UI 适配层。 |
| `services/` | 服务进程入口、启动配置、API 暴露和生命周期装配。 |
| `src/` | 可复用平台源码，包括领域模型、应用端口、运行时、网关、存储、协议和基础设施适配。 |
| `schemas/` | 模块、服务、工具和部署适配器之间共享的公共契约。 |
| `deploy/` | 部署和工程交付资产。 |
| `docs/` | 产品、架构、研发、AI 治理和发布文档。 |
| `tools/` | 仓库治理、CI 和工程工具。 |
| `tests/` | 测试和验证用例。 |
| `assets/` | 共享资源和设计资产。 |

## 架构入口

Huayan 的架构文档用于说明平台分层、代码边界、服务职责和纵切样板。新开发任务应先确认所属边界，再进入对应目录实现。

主要架构入口：

- [技术架构说明](docs/03-architecture/technical-architecture.md)
- [架构边界索引](docs/03-architecture/boundary-index.md)
- [AI 代理治理入口](AGENTS.md)
- [源码目录说明](src/README.md)
- [服务目录说明](services/README.md)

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
- Qt 代码只能在 `apps/*` 或明确命名的 Qt 适配层中。
- Qt 类型不能进入 `src/domain` 或 `src/application`。

## 从源码构建

当前尚未发布预构建二进制。典型本地构建依赖 CMake 和 Qt 6.8 LTS：

```bash
git clone --recursive https://github.com/skawu/huayan.git
cd huayan
cmake -B build -G Ninja -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.x -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## 应用入口

```bash
./build/bin/HuayanDesigner
./build/bin/HuayanRuntime --project <project-file.hy>
```

演示工程路径以当前维护的 `examples/` 和发布说明为准。

## 协作与治理

Huayan 使用 GitHub Issue 和 PR 管理任务、评审、验证和合并记录。AI 工具可以参与研发，但必须遵守仓库规则，不能绕过架构边界、验证要求和中文主体要求。

协作入口：

- [AI 代理入口](AGENTS.md)
- [AI Project OS](docs/05-ai-project-os/README_CN.md)
- [开发文档](docs/04-development/)
- [架构文档](docs/03-architecture/)

## 许可证

Huayan 以 [Apache License 2.0](LICENSE) 发布。
