# 华颜软件

> Huayan — 面向工业现场与工程交付的模型驱动工业应用平台

[![License](https://img.shields.io/badge/license-Apache%202.0-blue)](LICENSE)

[English](README.md) | 简体中文

---

## 什么是 Huayan

Huayan 是一个**面向工业现场与工程交付的模型驱动工业应用平台**。

它通过结构化工程模型、本地 Runtime、可复用组件、数据流、事件流和可验证交付资产，提供构建、运行、验证和交付工业应用的基础能力。

运行可视化是 Huayan 的一种交付形态。Huayan 的顶层产品方向是模型驱动工业应用构建与工程交付。

Huayan 是开源、本地优先并处于活跃开发阶段的项目。当前版本适合作为基础框架和体验版本使用，不应直接用于未经验证的生产环境。

---

## 按角色开始

| 用户角色 | 从这里开始 | 用途 |
|---|---|---|
| 评估者 | [什么是 Huayan](#什么是-huayan)、[路线图](#路线图)、[文档](#文档) | 了解定位、成熟度和版本边界 |
| 试用者 | [快速开始](#快速开始)、[示例](#示例)、`docs/07-release/` | 构建、运行示例、理解当前限制 |
| 产品 / PO / 业务负责人 | `docs/01-product/`、`docs/02-roadmap/` | 产品基线、业务架构、路线图、发布门禁 |
| 架构师 | `docs/03-architecture/` | 技术架构、模型、Runtime / Designer 边界 |
| 开发者 / 贡献者 | [快速开始](#快速开始)、`docs/04-development/` | 构建、测试、依赖和工程规范 |
| 设计师 / UI/UX | `docs/06-design/` | 设计系统、UI/UX 和视觉资产 |
| QA / 发布负责人 | `docs/07-release/`、`docs/02-roadmap/` | 发布检查、验证和已知限制 |
| AI Worker / PO 代理 | `AGENTS.md`、`docs/05-ai-project-os/local-ai-tooling-quickstart.md` | 接手规则、本地 AI 工具和协作入口 |

---

## 设计原则

1. **模型驱动，而非 UI 优先**：ProjectDocument / ProjectModel 是工程事实源。
2. **本地优先**：核心工程能力和 Runtime 验证应在无云依赖下工作。
3. **Runtime First**：只有 Runtime 能加载、验证或交付的能力，才真正形成产品价值。
4. **数据源隔离**：外部数据访问隔离在服务和适配层后，QML 不直接访问现场系统。
5. **DataFlow + EventFlow**：数据变化与动作执行分别建模。
6. **工业组件模型**：组件由元数据驱动，并可跨工程复用。
7. **可验证交付**：产品声明必须映射到发布门槛、样例、测试或明确的后续项。

---

## 架构摘要

```text
Designer
  -> 创建 / 编辑 .hy 工程文件
  -> ProjectDocument / ProjectModel
  -> Runtime
       -> Project loader
       -> RuntimeDataBridge
       -> TagService
       -> BindingEngine
       -> ActionExecutor
```

长期目标架构以文档中心中的产品、架构和模型文档为准：

- `docs/01-product/`
- `docs/architecture/technical-architecture.md`
- `docs/03-architecture/`
- `docs/README_CN.md`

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
./build/bin/SCADARuntime --project examples/runtime-minimal/minimal-demo.hy
```

更多开发、验证和发布说明见：

- `docs/04-development/`
- `docs/07-release/`

---

## 示例

| 目录 | 说明 |
|---|---|
| `examples/runtime-minimal/` | 最小 Runtime 演示 |
| `examples/projects/v1/` | V1 基线工程和更完整的功能样例 |
| `examples/projects/industry/` | 规划阶段的行业场景模板 |

---

## 当前版本边界

当前版本适合框架评估、示例体验和工程验证，不包含完整生产交付所需的全部能力。

当前版本不包含：

- 现场联调或设备级稳定性验证。
- 完整事件总线。
- 完整 Designer 绑定 / 动作编辑 UI。
- 完整行业模板资产。
- 生产级告警、趋势和历史服务。
- 完整跨平台发布矩阵。

---

## 路线图

Huayan 采用分阶段演进路线：

- Runtime 最小可信闭环。
- 工程模型与交付能力增强。
- 行业模板与 AI 工程助手 MVP。
- 可演示和试用的工程交付闭环。

路线图和发布门槛入口：`docs/02-roadmap/`

---

## 文档

文档中心：

- 中文：`docs/README_CN.md`
- 英文：`docs/README.md`

常用入口：

- 开发与工程：`docs/04-development/`
- 发布与验证：`docs/07-release/`
- AI Worker 接手规则：`AGENTS.md`
- 本地 AI 工具：`docs/05-ai-project-os/local-ai-tooling-quickstart.md`

---

## 许可证

Huayan 以 [Apache License 2.0](LICENSE) 发布。
