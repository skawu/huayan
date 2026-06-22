# Huayan（华颜）

[![License](https://img.shields.io/badge/license-Apache%202.0-blue)](LICENSE)

> 模型驱动工业应用平台 — 通过结构化工程模型，构建、运行、验证和交付工业应用。

[English](README.md) | 简体中文

---

## 什么是 Huayan

Huayan 是一个模型驱动工业应用平台。它提供结构化方式构建、运行、验证和交付工业应用——从 SCADA/HMI 风格运行时可视化，到物联网数据管道和工程交付工作流。

平台围绕 **ProjectDocument (.hy)** 结构化工程模型构建，该模型捕获完整的应用程序定义：标签、页面、绑定、动作、数据流、事件流和组件配置。模型是唯一的事实源——Designer 创建它，Runtime 执行它，服务扩展它。

---

## 功能概览

| 层次 | 能力 |
|---|---|
| **Designer** | IEC 61499 功能块模型编辑器、画布拖放、组件库、验证、工程管理 |
| **Runtime** | 工程加载器、标签服务、绑定引擎（标签 → UI 属性）、动作执行器、模拟/静态数据 |
| **IEC 61499** | 功能块类型系统（BasicFunctionBlock, SIFB, CompositeFB）、FB 注册表、运行时集成 |
| **消息总线** | 嵌入式 MQTT 5.0 总线、Sparkplug B Topic 模型、协议适配器（Modbus, OPC UA, CAN） |
| **验证** | 7 规则模型验证器（ProjectValidator）、文本编码检查、CTest 基线 |
| **服务** | 实时数据服务（C++20）、MQTT 桥接、工程管理、Go 用户服务（认证/RBAC/审计） |

---

## 架构

```
┌────────────────────────────────────────────────────────────┐
│                        Designer                            │
│  (QML UI, 模型编辑器, 画布, 组件库, ...)                   │
└──────────────┬─────────────────────────────────────────────┘
               │ 创建 / 编辑 .hy 工程文件
               ▼
┌────────────────────────────────────────────────────────────┐
│              ProjectDocument / ProjectModel                 │
│  (tags, pages, bindings, actions, FBNetworks, alarms, ...) │
└────┬───────────────────┬──────────────────┬────────────────┘
     │                   │                  │
     ▼                   ▼                  ▼
┌──────────┐   ┌──────────────────┐   ┌──────────────┐
│ Runtime  │   │    Services      │   │  Gateways    │
│ (C++20)  │   │  (C++20/Go/Py)   │   │ (C/C++20)    │
│          │   │                  │   │              │
│ TagSvc   │   │  实时数据服务     │   │  Modbus      │
│ BindEng  │   │  MQTT 桥接       │   │  OPC UA      │
│ ActionEx │   │  工程管理服务     │   │  CAN         │
│ 页面渲染  │   │  用户/RBAC(Go)  │   │  MQTT Broker │
│          │   │  历史数据(Py)    │   │              │
│ 单进程模式│   │  AI 服务(Py)    │   │              │
└──────────┘   └──────────────────┘   └──────────────┘
     │                  │                    │
     └──────────────────┴────────────────────┘
                        │
                        ▼
              ╔════════════════╗
              ║  MQTT 5.0 Bus  ║  ← Sparkplug B + _sys/ topics
              ╚════════════════╝
```

平台支持两种部署模式：
- **单机模式**（单进程，无外部依赖）— 开发、测试和小规模部署
- **分布式模式**（Docker Compose 微服务）— 生产环境和多节点部署

---

## 快速开始

当前尚未分发预构建二进制，请从源码构建：

```bash
git clone --recursive https://github.com/skawu/huayan.git
cd huayan
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt/6.8.3/gcc_64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

运行 Runtime 加载最小演示工程：

```bash
./build/bin/HuayanRuntime --project examples/runtime-minimal/minimal-demo.hy
```

启动 Designer：

```bash
./build/bin/HuayanDesigner
```

---

## 示例

| 目录 | 说明 |
|---|---|
| `examples/runtime-minimal/` | Runtime 最小演示工程 |
| `examples/projects/v1/` | V1 基线工程与更完整的功能覆盖 |
| `examples/projects/industry/` | 行业场景模板（规划中） |

---

## 项目状态

Huayan 处于活跃开发阶段。当前版本基线为 **V0.3.x**（Designer 工具链和平台基础）。

| 领域 | 状态 |
|---|---|
| IEC 61499 FB 框架 (V0.2.x) | ✅ 完成 — 类型系统、注册表、验证、序列化、嵌套 FB |
| Runtime 最小闭环 (V0.1.x) | ✅ 完成 — 工程加载、标签服务、绑定引擎、动作执行、页面渲染 |
| Designer 模型编辑器 (V0.3.0) | ✅ 完成 — 设备模型树、FB 画布、属性面板、验证、撤销/重做 |
| 画布与组件库 (V0.3.1) | ✅ 完成 — 拖放 FB 放置、连接线、组件库面板 |
| 工程管理 (V0.3.2) | ✅ 完成 — 工程树、创建/打开/保存工作流 |
| Go 用户服务 (认证/RBAC) | ✅ 功能可用 — 注册、登录、JWT、RBAC、审计日志 |
| MQTT 桥接适配器 | ✅ 功能可用 — 与 Sparkplug B 的双向数据流 |
| 实时数据服务 (V0.4.x) | 🏗 规划中 — 纯 C++20 服务，标签订阅 |
| 协议网关 (V0.4.x) | 🏗 规划中 — Modbus、OPC UA、CAN 适配器 |
| Docker Compose 部署 (V0.5.x) | 🏗 规划中 — 多服务编排 |
| AI 服务 / 模型市场 (V0.7.x) | 🏗 规划中 — 推理端点、模型共享 |
| K8S 部署 (V1.0.x) | 🔭 未来 — 生产级编排 |

当前开发状态：V0.2.x–V0.3.x 已完成。V0.4.x–V0.8.x 积极开发中。

实时路线图和发布门禁 → `docs/02-roadmap/`

## 文档

| 领域 | 位置 |
|---|---|
| 产品与业务 | `docs/01-product/` |
| 路线图与规划 | `docs/02-roadmap/` |
| 架构与模型 | `docs/03-architecture/` |
| 开发与工程 | `docs/04-development/` |
| AI 项目操作系统 | `docs/05-ai-project-os/` |
| 设计与 UX | `docs/06-design/` |
| 发布与 QA | `docs/07-release/` |
| 治理 | `docs/00-project/` |

---

## 贡献

本项目采用 AI 辅助工作流进行开发。AI Worker 接手入口：

- `AGENTS.md` — 根入口和治理规则
- `docs/05-ai-project-os/` — AI Project OS 框架

人工贡献者：参见 `docs/04-development/` 了解构建和工程规范。

---

## 许可证

Huayan 以 [Apache License 2.0](LICENSE) 发布。
