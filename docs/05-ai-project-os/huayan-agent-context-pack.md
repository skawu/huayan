# Huayan Agent Context Pack

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-21
> 关联：#355、#431、#435、#440

## 概述

Agent Context Pack 是所有 Huayan AI Agent 的默认压缩上下文入口。普通任务（token-budget S/M）只需读取 Context Pack，不再读取全部规范文档，从而降低 Token 成本。

高风险任务（token-budget L/XL）仍需读取完整规范。

Context Pack **仅作为默认上下文入口**，不替代现有完整规范。当完整规范内容与 Context Pack 不一致时，以完整规范为准。

---

## Context Pack 内容

### 1. 项目定义

Huayan 是**模型驱动工业应用平台**（不是传统 SCADA/HMI 平台）。

- Qt 6 / QML / C++ / CMake 是固定技术主线。
- Runtime First，Runtime 承载最终产品价值。
- Designer 是工程模型编辑器，不是产品价值的唯一载体。
- ProjectDocument（.hy 文件）是工程事实源。
- 协议接入必须经过 ProtocolAdapter 链路，QML 禁止直连。
- SCADA/HMI 是 Runtime 的一种交付形态，不是平台顶层定义。

### 2. 开发规范

- 每个 Issue 有明确范围和 Atomic Task Gate。
- 变更必须通过 PR 提交，PR body 包含关联 Issue、变更范围、不做范围、验证。
- 本地验证优先于 CI（Actions 额度有限时）。
- 完成定义：Issue completed = PR merged-main + source branch deleted + result written back。

### 3. PO / worker 协调硬门禁

- `docs/05-ai-project-os/po-worker-coordination-hard-gate.md` 是 PO、PO 代理、worker/Codex/DeepSeek TUI 协调交互的硬门禁。
- 聊天只允许传 GitHub 指针，不允许下发完整任务正文、详细步骤、验收标准、停止条件或文件级修改清单。
- PO 给 worker 的聊天格式必须是：`#236 已更新，请按 Huayan AI 开发规范从 GitHub Issue #236 领取 Batch ID: <BATCH_ID>。不要以本聊天内容作为任务源。`
- worker 聊天回复只能包含三行：`状态 / 对象 / 下一步`。
- worker 聊天回复不得包含结果、验证、命令输出、文件清单、执行明细或复盘说明；详细内容必须先回写 GitHub。
- PO 代理复核必须回 GitHub 读取 Issue / PR / Batch Result / 评论，不得依据 worker 聊天汇报直接裁决。
- 未被 Project Owner 明确要求讨论、复盘、分析原因或比较方案时，PO 代理默认处于工作状态。
- PO 代理工作状态输出必须使用：`状态 / 对象 / 你需要转发给 worker / 下一步`。
- `你需要转发给 worker` 字段必须单独出现；需要转发时给出 GitHub 指针，不需要时写 `N/A`。

### 4. 批量任务协作

- Batch Task Package 在 #236 发布，worker 领取后在 #236 回写 claimed。
- 每个子任务完成后必须先自复核再通知 PO 代理。
- 自复核覆盖：scope / non-scope / PR body / validation / diff hygiene / known risks。
- 批次终态：worker 最多回写 closure-ready，completed 仅 PO 代理回写。

### 5. Token 成本控制

- 每个任务在 Intake 时标注 token-budget: S/M/L/XL。
- 质量门禁不降级（Atomic Task Gate、本地验证、PR、Owner Gate、完成定义）。
- 脚本优先、小模型优先、强模型专事专用。
- 回写使用短格式。

### 6. 关键路径

| R/📄/🔧 | 路径 | 说明 |
|---------|------|------|
| 📄 | AGENTS.md | AI 统一接手入口 |
| 📄 | docs/05-ai-project-os/agent-handoff-index.md | AI 接手索引 |
| 📄 | docs/05-ai-project-os/po-worker-coordination-hard-gate.md | PO / worker 协调交互硬门禁 |
| 📄 | docs/05-ai-project-os/po-human-forwarding-protocol.md | PO 人工转发指针规范 |
| 📄 | docs/05-ai-project-os/ai-development-standard.md | AI 开发总规范 |
| 📄 | docs/05-ai-project-os/ai-token-cost-control.md | Token 成本控制规范 |
| 📄 | docs/05-ai-project-os/batch-pipeline-self-review-protocol.md | Batch 协作与自复核规范 |
| 📄 | docs/05-ai-project-os/atomic-task-local-validation-branch-cleanup.md | Atomic Task 与本地验证 |
| 📄 | README.md | 产品入口 |
| 📄 | docs/00-project/documentation-index.md | 文档索引 |
| 📄 | docs/01-product/business-architecture.md | 业务架构（canonical） |
| 📄 | docs/03-architecture/technical-architecture.md | 技术架构（canonical） |
| 📄 | docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md | Runtime MQTT 架构（canonical） |
| R | runtime/ | Runtime 源码 |
| R | shared/core/ | 核心服务与模型代码 |
| R | tests/ | 测试目录 |
| 🔧 | build.sh / build.bat | 构建脚本 |

### 7. 禁止事项

- 禁止把 Huayan 定义为单纯 SCADA/HMI 平台。
- 禁止修改 workflow。
- 禁止 QML 直连协议。
- 禁止把 API Key / Secret 提交到仓库。
- 禁止 AI 直接修改 Runtime 控制闭环。
- 禁止把聊天长文作为 worker 任务源。
- 禁止在聊天中向 worker 下发完整任务正文或验收标准。
- 禁止 worker 在聊天中展开结果、验证、命令输出或执行明细。
- 禁止 PO 代理在工作状态下无休止与 PO 聊天；除非 PO 明确要求讨论，否则必须输出推进任务所需的简短状态。

### 8. 变更流程

```
Issue Intake → token-budget 标注 → Atomic Task Gate 检查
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
| XL | 完整规范（13+ 份文档）+ Issue 历史 + 相关源码 |

### 首次接手

首次接手 Huayan 的 AI Agent 仍需读取完整接手流程（AGENTS.md → 接手索引 → PO/worker 协调硬门禁 → AI 开发规范 → Context Pack → 当前 Issue）。

Context Pack 是首次接手后的日常任务默认入口，不能替代首次完整初始化。

---

## 与现有规范的关系

- Context Pack 不替代 `AGENTS.md`、`ai-development-standard.md`、`agent-handoff-index.md`、`po-worker-coordination-hard-gate.md` 等规范文档。
- 当 Context Pack 与上述规范冲突时，以完整规范为准。
- `AGENTS.md` 保持统一接手入口地位不变。
