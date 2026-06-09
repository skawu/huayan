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
| 开发者 / 贡献者 | [快速开始](#快速开始)、[本地 AI 工具](#本地-ai-工具)、`docs/04-development/`、`tests/README.md` | 构建、测试、依赖、本地 AI 工具、安全、CI 指南 |
| 设计师 / UI/UX | `docs/06-design/` | 设计系统、UI/UX、视觉资产 |
| QA / 发布负责人 | `docs/07-release/`、`docs/02-roadmap/` | 发布检查、验证、已知限制 |
| AI Worker / PO 代理 | `AGENTS.md`、`docs/05-ai-project-os/` | 接手、任务执行、Batch、PO / worker 协调 |
| 维护者 / 治理负责人 | `docs/00-project/` | 文档治理、决策记录、归档规则 |

### 本地 AI 工具

<<<<<<< HEAD
开发人员应能 clone Huayan 后，根据 README 完成本地 AI 工具部署，初始化 CodeGraph 本地索引，让工具读取项目规范并完成自初始化，然后指定 GitHub Issue 让 AI 开始工作。
=======
开发人员应能 clone Huayan 后，根据 README 完成本地 AI 工具部署，让工具读取项目规范并完成自初始化，然后指定 GitHub Issue 让 AI 开始工作。
>>>>>>> origin/docs/local-ai-tooling-onboarding

入口：

- `docs/05-ai-project-os/local-ai-tooling-quickstart.md`
- `AGENTS.md`
- `docs/05-ai-project-os/README_CN.md`

<<<<<<< HEAD
只读本地自检：

```bash
python tools/ai-governance/check_local_ai_tooling.py
```

CodeGraph 是默认本地 Code Intelligence / Impact Analysis 适配器。安装 CodeGraph CLI 后，在仓库根目录初始化本地索引：

```bash
codegraph init -i
python tools/ai-governance/check_local_ai_tooling.py --strict-codegraph
```

如果要求本地至少存在一种 AI CLI 候选工具，可使用严格模式：

```bash
python tools/ai-governance/check_local_ai_tooling.py --strict-ai-cli
```

=======
>>>>>>> origin/docs/local-ai-tooling-onboarding
期望流程：

```text
git clone
  -> README_CN
<<<<<<< HEAD
  -> 运行本地 AI 工具自检
  -> 按需安装本地 AI 工具和 CodeGraph
  -> 初始化 CodeGraph 本地索引
=======
  -> 安装本地 AI 工具
>>>>>>> origin/docs/local-ai-tooling-onboarding
  -> 在仓库根目录启动工具
  -> 工具读取 AGENTS.md 和 docs/05-ai-project-os/
  -> 开发人员提供 GitHub Issue 号
  -> AI 按 Issue / Branch / PR / Validation 工作
```

<<<<<<< HEAD
本地 AI 工具不得默认启用 MCP、hooks、webhook、外部 Skill Pack、自动修复循环、自动合并或自动关闭 Issue。`.codegraph/` 必须保留在本地且不得提交。
=======
本地 AI 工具不得默认启用 MCP、hooks、webhook、外部 Skill Pack、CodeGraph 索引、自动修复循环、自动合并或自动关闭 Issue。
>>>>>>> origin/docs/local-ai-tooling-onboarding

---

## 设计原则

1. **模型驱动，而非 UI 优先** — ProjectDocument / ProjectModel 是工程事实源。
2. **本地优先** — 核心工程能力和 Runtime 验证应在无云依赖下工作。
3. **Runtime First** — 只有 Runtime 能加载、验证或交付的能力，才真正形成产品价值。
4. **数据源隔离** — 外部数据访问隔离在服务和适配层后，QML 不直接访问现场系统。
5. **DataFlow + EventFlow** — 数据变化与动作执行分别建模。
6. **工业组件模型** — 组件由元数据驱动，并可跨工程复用。
7. **可验证交付** — 产品声明必须映射到发布门槛、样例、测试或明确的后续项。

---

## 架构

```text
Designer
  └─ 创建 / 编辑 .hy 工程文件
        ↓
ProjectDocument / ProjectModel
  ├─ tags
  ├─ pages / components
  ├─ bindingModels
  ├─ actionModels
  └─ 规划扩展：dataSources / alarms / trends
        ↓
Runtime
  ├─ Project loader
  ├─ RuntimeDataBridge
  ├─ TagService
  ├─ BindingEngine       tag value → UI property
  ├─ ActionExecutor      UI event → action execution
  └─ Mock / Static data  V0.1 验证基线
```

长期目标架构以以下文档为准：

- `docs/01-product/business-architecture.md`
- `docs/03-architecture/technical-architecture.md`
- `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`
- `docs/03-architecture/project-document-model.md`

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

开发者文档正在迁移到 `docs/04-development/`。迁移期间，部分旧构建文档可能仍位于 `docs/developer/`。

---

## 示例

| 目录 | 说明 |
|---|---|
| `examples/runtime-minimal/` | V0.1 验证基线的最小 Runtime 演示 |
| `examples/projects/v1/` | V1 基线工程和更完整的功能样例 |
| `examples/projects/industry/` | 规划阶段的行业场景模板 |

---

## 当前验证状态

本地验证是主要验证方式。GitHub Actions 额度当前有限。

| 检查项 | 状态 | 方式 |
|---|---|---|
| Runtime 最小发布门槛 | 已完成，可进入演示 / 发布评审 | `docs/02-roadmap/v0.1-runtime-release-gate.md` |
| 构建 | 在维护者本地环境通过 | 本地 |
| CTest | 最新本地验证基线中 7/7 测试程序通过 | `ctest --output-on-failure` |
| 文本编码检查 | 最新本地验证基线中通过 | `check_text_encoding.py` |
| CI | 额度有限 | 仅关键 PR |
| 预构建二进制分发 | 尚未 | — |

---

## 当前版本不包含

- 具体数据接入能力的产品基线。
- 现场联调或设备级稳定性验证。
- 完整事件总线。
- 完整 Designer 绑定/动作编辑 UI。
- 完整行业模板资产。
- 生产级告警/趋势/历史服务。
- 跨平台 CI/CD 矩阵。

---

## 路线图

- **V0.1.0.0**：Runtime 最小可信闭环。
- **V0.2.0.0**：工程模型与交付能力增强。
- **V0.3.0.0**：行业模板与 AI 工程助手 MVP。
- **V1.0.0.0**：可演示和试用的工程交付闭环。

详细发布门槛：`docs/02-roadmap/v0.1-runtime-release-gate.md`

---

## 文档

文档中心：

- 英文：`docs/README.md`
- 中文：`docs/README_CN.md`

当前文档治理与双语结构：

- `docs/00-project/documentation-information-architecture_CN.md`
- `docs/00-project/documentation-information-architecture_EN.md`
- `docs/00-project/documentation-governance-standard.md`
- `docs/00-project/documentation-target-tree.md`
- `docs/00-project/documentation-migration-plan.md`

主要文档类别：

| 类别 | 目录 |
|---|---|
| Project / Governance | `docs/00-project/` |
| Product / Business | `docs/01-product/` |
| Roadmap / Planning | `docs/02-roadmap/` |
| Architecture / Model | `docs/03-architecture/` |
| Development / Engineering | `docs/04-development/` |
| AI Project OS | `docs/05-ai-project-os/` |
| Design / UX / Assets | `docs/06-design/` |
| Release / QA | `docs/07-release/` |
| Archive / Historical | `docs/archive/` |

---

## 许可证

Huayan 以 [Apache License 2.0](LICENSE) 发布。

维护者/AI 工作流入口：`AGENTS.md`
