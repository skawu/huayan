# Huayan Agent Context Pack

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-29
> 关联：#355、#431、#435、#440、#619、#624

## 概述

Agent Context Pack 是所有 Huayan AI Agent 的默认压缩上下文入口。普通任务（token-budget S/M）只需读取 Context Pack，不再读取全部规范文档，从而降低 Token 成本。

高风险任务（token-budget L/XL）仍需读取完整规范。

Context Pack 仅作为默认上下文入口，不替代现有完整规范。当完整规范内容与 Context Pack 不一致时，以完整规范为准。

---

## Context Pack 内容

### 1. 项目定义

Huayan 是模型驱动工业应用平台，不是传统 SCADA/HMI 平台。

- Qt 6 / QML / C++ / CMake 是固定技术主线。
- Runtime First，Runtime 承载最终产品价值。
- Designer 是工程模型编辑器，不是产品价值的唯一载体。
- ProjectDocument（.hy 文件）是工程事实源。
- 协议接入必须经过 ProtocolAdapter 链路，QML 禁止直连。
- SCADA/HMI 是 Runtime 的一种交付形态，不是平台顶层定义。

### 2. AI Project OS 主链

Huayan 当前 AI 协作制度按四段理解：

1. `AGENTS.md`：唯一根入口，定义项目级 AI 进入边界。
2. `docs/05-ai-project-os/ai-project-os-core.md`：AI Project OS Core，定义 Work Item / Spec / Plan / Change / Validation / Review / Gate / Record 等工具无关制度对象。
3. `docs/05-ai-project-os/huayan-implementation-profile.md`：Huayan Implementation Profile，把 Core 适配到 Huayan 的产品定位、GitHub 事实源、Qt/QML 技术主线、Owner Gate 与验证方式。
4. `docs/05-ai-project-os/tool-adapter-policy.md`：Tool Adapter Policy，把 OpenSpec、OpenCode、Oh-My-OpenAgent、外部 Skill、MCP、hooks 等工具挂载到制度节点。

核心原则：先抽象制度，再挂工具适配器。工具可以实现节点，但不能拥有节点。

### 3. 开发规范

- 每个 Issue 有明确范围和 Atomic Task Gate。
- 变更必须通过 PR 提交，PR body 包含关联 Issue、变更范围、不做范围、验证。
- 本地验证优先于 CI（Actions 额度有限时）。
- 完成定义：Issue completed = PR merged-main + source branch deleted + result written back。

### 4. PO / worker 协调硬门禁

- `docs/05-ai-project-os/po-worker-coordination-hard-gate.md` 是 PO、PO 代理、worker/Codex/DeepSeek TUI 协调交互的硬门禁。
- 聊天只允许传 GitHub 指针，不允许下发完整任务正文、详细步骤、验收标准、停止条件或文件级修改清单。
- PO 给 worker 的聊天格式必须是：`#236 已更新，请按 Huayan AI 开发规范从 GitHub Issue #236 领取 Batch ID: <BATCH_ID>。不要以本聊天内容作为任务源。`
- worker 聊天回复只能包含三行：`状态 / 对象 / 下一步`。
- worker 聊天回复不得包含结果、验证、命令输出、文件清单、执行明细或复盘说明；详细内容必须先回写 GitHub。
- PO 代理复核必须回 GitHub 读取 Issue / PR / Batch Result / 评论，不得依据 worker 聊天汇报直接裁决。

### 5. 批量任务协作

- Batch Task Package 在 #236 发布，worker 领取后在 #236 回写 claimed。
- 每个子任务完成后必须先自复核再通知 PO 代理。
- 自复核覆盖：scope / non-scope / PR body / validation / diff hygiene / known risks。
- 批次终态：worker 最多回写 closure-ready，completed 仅 PO 代理回写。

### 6. Token 成本控制

- 每个任务在 Intake 时标注 token-budget: S/M/L/XL。
- 质量门禁不降级（Atomic Task Gate、本地验证、PR、Owner Gate、完成定义）。
- 脚本优先、小模型优先、强模型专事专用。
- 回写使用短格式。
- Issue 只保留任务入口、范围、不做范围、状态和关联 Spec；详细规格放 Spec，计划放 Plan，证据放 PR / Record。

### 7. 工具适配边界

- OpenSpec 是 Spec 节点适配器，不替代 GitHub Issue、Issue 模板、AGENTS.md 或 Owner Gate。
- OpenCode 是 Execution 节点可选 Runtime，不拥有特殊项目权限。
- Oh-My-OpenAgent 是 OpenCode 协作增强层，Prometheus / Atlas / Hephaestus / Team Mode 都必须服从 Huayan 任务边界。
- `.omo/plans/` 和 `.omo/boulder.json` 是工具输出与运行状态，不是 canonical 规范源。
- OpenGraph 当前不进入核心研发流程；只有官网、发布页、文档站、链接预览或品牌传播有真实需求时，才可作为 Publishing / Branding Adapter 评估。
- 外部工具、插件、Skill、MCP、Webhook、网络权限和凭据必须按 `tool-adapter-policy.md` 触发对应审查或 Owner Gate。

### 8. 关键路径

| 类型 | 路径 | 说明 |
|---|---|---|
| 文档 | `AGENTS.md` | AI 统一根入口 |
| 文档 | `docs/05-ai-project-os/README.md` | AI Project OS 目录入口 |
| 文档 | `docs/05-ai-project-os/README_CN.md` | AI Project OS 中文目录入口 |
| 文档 | `docs/05-ai-project-os/ai-project-os-core.md` | 工具无关制度内核 |
| 文档 | `docs/05-ai-project-os/huayan-implementation-profile.md` | Huayan 项目适配 Profile |
| 文档 | `docs/05-ai-project-os/tool-adapter-policy.md` | 工具适配器治理策略 |
| 文档 | `docs/05-ai-project-os/agent-handoff-index.md` | AI 接手索引 |
| 文档 | `docs/05-ai-project-os/po-worker-coordination-hard-gate.md` | PO / worker 协调交互硬门禁 |
| 文档 | `docs/05-ai-project-os/ai-development-standard.md` | AI 开发总规范 |
| 文档 | `docs/05-ai-project-os/ai-token-cost-control.md` | Token 成本控制规范 |
| 文档 | `docs/05-ai-project-os/batch-pipeline-self-review-protocol.md` | Batch 协作与自复核规范 |
| 文档 | `docs/05-ai-project-os/atomic-task-local-validation-branch-cleanup.md` | Atomic Task 与本地验证 |
| 文档 | `README.md` | 产品入口 |
| 文档 | `docs/00-project/documentation-index.md` | 文档索引 |
| 文档 | `docs/01-product/business-architecture.md` | 业务架构（canonical） |
| 文档 | `docs/03-architecture/technical-architecture.md` | 技术架构（canonical） |
| 文档 | `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` | Runtime MQTT 架构（canonical） |
| 目录 | `runtime/` | Runtime 源码 |
| 目录 | `shared/core/` | 核心服务与模型代码 |
| 目录 | `tests/` | 测试目录 |

### 9. 禁止事项

- 禁止把 Huayan 定义为单纯 SCADA/HMI 平台。
- 禁止修改 workflow。
- 禁止 QML 直连协议。
- 禁止 AI 直接修改 Runtime 控制闭环。
- 禁止把聊天长文作为 worker 任务源。
- 禁止在聊天中向 worker 下发完整任务正文或验收标准。
- 禁止 worker 在聊天中展开结果、验证、命令输出或执行明细。
- 禁止把 OpenSpec、`.opencode/`、`.omo/`、外部插件或工具输出当作 canonical 规范源。
- 禁止为了凑工具组合而把 OpenGraph 写入研发主流程。
- 禁止 PO 代理在工作状态下无休止与 PO 聊天；除非 PO 明确要求讨论，否则必须输出推进任务所需的简短状态。

### 10. 变更流程

```text
Issue Intake → token-budget 标注 → Atomic Task Gate 检查
    → Spec / Plan（按任务复杂度需要）
    → 创建分支 → 本地验证 → 创建 PR → 自复核
    → PO 代理复核 → merged-main → source branch deleted
    → Issue 回写完成
```

所有仓库文件变更必须通过标准 PR 流程提交。治理类任务（文档、规范）允许在 PR body 中注明治理任务属性，仍须通过标准 PR + 回写流程。

---

## 分层读取规则

| Budget | 上下文 |
|--------|--------|
| S | Context Pack + 当前 Issue + PO/worker 协调硬门禁 |
| M | Context Pack + 相关源码文件 + 当前 Issue + PO/worker 协调硬门禁 |
| L | Context Pack + 相关规范文档 + 相关源码 + 当前 Issue |
| XL | 完整规范（Core/Profile/Adapter + 相关专项协议）+ Issue 历史 + 相关源码 |

### 首次接手

首次接手 Huayan 的 AI Agent 仍需读取完整接手流程（AGENTS.md → AI Project OS 目录入口 → Core/Profile/Adapter → 接手索引 → PO/worker 协调硬门禁 → AI 开发规范 → Context Pack → 当前 Issue）。

Context Pack 是首次接手后的日常任务默认入口，不能替代首次完整初始化。

---

## 与现有规范的关系

- Context Pack 不替代 `AGENTS.md`、`ai-project-os-core.md`、`huayan-implementation-profile.md`、`tool-adapter-policy.md`、`ai-development-standard.md`、`agent-handoff-index.md`、`po-worker-coordination-hard-gate.md` 等规范文档。
- 当 Context Pack 与上述规范冲突时，以完整规范为准。
- `AGENTS.md` 保持统一接手入口地位不变。
- Context Pack 不得引用不存在文件；所有关键路径必须能在 main 上找到。
