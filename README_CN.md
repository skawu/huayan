# 华颜软件

> Huayan — 面向工业现场与工程交付的模型驱动工业应用平台

[![License](https://img.shields.io/badge/license-Apache%202.0-blue)](LICENSE)

[English](README.md) | 简体中文

---

## 目录

- [什么是 Huayan](#什么是-huayan)
- [为什么选择 Huayan](#为什么选择-huayan)
- [设计原则](#设计原则)
- [架构](#架构)
- [ProjectDocument 模型](#projectdocument-模型)
- [快速开始](#快速开始)
- [示例](#示例)
- [当前验证状态](#当前验证状态)
- [当前版本不包含](#当前版本不包含)
- [路线图](#路线图)
- [文档](#文档)
- [许可证](#许可证)

---

## 什么是 Huayan

Huayan 是一个**面向工业现场与工程交付的模型驱动工业应用平台**。

它通过结构化工程模型、本地 Runtime、可复用组件、数据流、事件流和可验证交付资产，提供构建、运行、验证和交付工业应用的基础能力。

运行可视化是 Huayan 的一种交付形态。Huayan 的顶层产品方向是模型驱动工业应用构建与工程交付。

### 当前版本状态

Huayan 是开源、本地优先并处于活跃开发阶段的项目。当前版本适合作为基础框架和体验版本使用，不应直接用于未经验证的生产环境。

---

## 为什么选择 Huayan

- **模型驱动** — 工程模型是唯一事实源，UI、数据流、事件流和交付资产都应从模型导出或被模型校验。
- **本地优先** — Designer 和 Runtime 在本地运行，不依赖云服务。
- **Runtime First** — Runtime 是交付价值的载体，Designer 是模型编辑器，Runtime 证明工程是否能运行。
- **DataFlow + EventFlow** — Runtime 将数据更新与用户或系统事件分离建模。
- **受控数据接入** — 外部数据通过受控服务边界进入 Runtime，QML 不直接连接现场系统。
- **面向交付** — 验证、诊断、样例和文档都是产品的一部分。
- **开源** — Huayan 以 Apache License 2.0 发布。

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

> 注：上图为 V0.1 本地最小闭环架构示意。长期目标架构以 `docs/01-product/business-architecture.md`、`docs/03-architecture/technical-architecture.md` 和 `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` 三份 canonical 架构文档为准。

### 数据流

```text
Mock / Static 数据或受控数据接入
    → RuntimeDataBridge
    → TagService
    → BindingEngine
    → UI 属性
```

### 事件流

```text
UI 事件
    → ActionModel
    → ActionExecutor
    → writeTag / switchPage / 结构化日志
```

具体数据接入能力可以作为技术探索或后续版本输入存在。除非被 release gate 明确列入并由 Project Owner 裁决，否则它们不会自动成为 V0.1 产品基线的一部分。

---

## ProjectDocument 模型

Huayan 工程使用 `.hy` 文件（JSON 格式）。ProjectDocument / ProjectModel 是描述 tags、页面、绑定和动作的事实源。

完整规范：`docs/03-architecture/project-document-model.md`

---

## 快速开始

### 体验者

当前尚未分发预构建二进制，请按开发者路径从源码构建。

### 开发者

**前置条件：**

- CMake 3.22+
- Qt 6.8.3（Linux）或 Qt 6.8+（Windows）
- C/C++ 编译器：gcc、Clang 或 MSVC
- 需要时初始化 Git submodule

**构建：**

```bash
git clone --recursive https://github.com/skawu/huayan.git
cd huayan
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt/6.8.3/gcc_64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

**运行测试：**

```bash
ctest --test-dir build --output-on-failure
```

**运行 Runtime 加载最小演示工程：**

```bash
./build/bin/SCADARuntime --project examples/runtime-minimal/minimal-demo.hy
```

详细构建说明：`docs/04-development/cmake-build-and-install.md`

---

## 示例

| 目录 | 说明 |
|------|------|
| `examples/runtime-minimal/` | V0.1 验证基线的最小 Runtime 演示 |
| `examples/projects/v1/` | V1 基线工程和更完整的功能样例 |
| `examples/projects/industry/` | 规划阶段的行业场景模板 |

规划中的行业场景：煤矿、电力、能源、油气、安防、工厂、钢铁、化工、水务、交通。

---

## 当前验证状态

**本地验证是主要验证方式。** GitHub Actions 额度当前有限。

| 检查项 | 状态 | 方式 |
|--------|------|------|
| Runtime 最小发布门槛 | ✅ 已完成，可进入演示 / 发布评审 | `docs/02-roadmap/v0.1-runtime-release-gate.md` |
| 构建 | ✅ 在维护者本地环境通过 | 本地 |
| CTest | ✅ 最新本地验证基线中 7/7 测试程序通过 | `ctest --output-on-failure` |
| 文本编码检查 | ✅ 最新本地验证基线中通过 | `check_text_encoding.py` |
| CI | ⚠️ 额度有限 | 仅关键 PR |
| 预构建二进制分发 | ❌ 尚未 | — |

---

## 当前版本不包含

- **具体数据接入能力的产品基线** — 相关代码可以作为技术探索存在，但 V0.1 通过 Mock / Static 数据验证，除非后续 release gate 明确说明。
- **现场联调或稳定性验证** — 不属于当前发布门槛。
- **完整事件总线** — `emitEvent` 等 EventFlow 动作仍主要输出结构化日志。
- **完整 Designer 绑定/动作编辑 UI** — 部分编辑仍可能需要直接修改 `.hy` JSON。
- **完整行业模板资产** — 当前行业目录是规划资产，不是完整可运行模板包。
- **生产级告警/趋势/历史服务** — 仍属于后续能力。
- **跨平台 CI/CD 矩阵** — CI 受额度限制，不是唯一发布门槛。

---

## 路线图

- **V0.1.0.0**：Runtime 最小可信闭环 — ProjectModel / ProjectDocument → DataFlow → EventFlow → Mock / Static 验证 → Diagnostics。
- **V0.2.0.0**：工程模型与交付能力增强 — 校验、诊断、日志、schema 演进、交付包。
- **V0.3.0.0**：行业模板与 AI 工程助手 MVP — 主行业做深、外部模型 API 接入、ContextBuilder、ToolRegistry、校验与人工确认。
- **V1.0.0.0**：可演示和试用的工程交付闭环 — Designer / Runtime 体验、可运行行业模板、交付文档、运行诊断、可配置 AI API、审计和回滚。

详细发布门槛：`docs/02-roadmap/v0.1-runtime-release-gate.md`

---

## 文档

| 读者 | 文档 |
|------|------|
| 文档中心 | `docs/README.md` |
| 产品基线 | `docs/01-product/product-rebaseline.md` |
| 发布门槛 | `docs/02-roadmap/v0.1-runtime-release-gate.md` |
| 架构 | `docs/03-architecture/project-document-model.md` |
| 构建 | `docs/04-development/cmake-build-and-install.md` |
| 开发者 | `docs/04-development/developer-quickstart.md` |
| 测试 | `tests/README.md` |
| CI | `docs/04-development/ci-cost-and-trigger-strategy.md` |
| 架构（canonical） | `docs/01-product/business-architecture.md` |
| | `docs/03-architecture/technical-architecture.md` |
| | `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` |
| 文档索引 | `docs/00-project/documentation-index.md` |
| 文档审计 | `docs/00-project/documentation-cleanup-audit.md` |
| AI 开发 | `AGENTS.md`, `docs/05-ai-project-os/` |

---

## 许可证

Huayan 以 [Apache License 2.0](LICENSE) 发布。

维护者/AI 工作流入口：`AGENTS.md`
