# Huayan AI Agent 接手索引

> Status: canonical
> Last updated: 2026-05-29
> Issue: #619
> 新 AI / 新 Agent 首次接手 Huayan 时，按本索引顺序完成初始化和任务领取。

## 接手总流程

```text
AGENTS.md → 接手索引（本文）→ AI Project OS Core/Profile/Adapter → PO/worker 协调硬门禁 → AI 开发规范 → 项目原则 → GitHub 状态检查 → 输出初始化报告 → Issue Intake → Atomic Task Gate → 本地验证 → PR → merged-main → 源分支删除
```

---

## 第一步：读取 AGENTS.md

仓库根目录 `AGENTS.md` 是所有 AI Agent 的统一接手入口。

完成标准：已读取 AGENTS.md，理解项目定义、AI 开发规范、PO/worker 协调硬门禁、PO 人工转发指针规范、Atomic Task Gate、本地验证优先、Actions 失败分类、源分支删除必选规则与完成定义。

---

## 第二步：按顺序读取必读文档

以下文档构成 Huayan 项目认知基础，**首次接手必须全部读取**。

> 日常任务按 token-budget 分层读取（S/M 读 Context Pack + 当前 Issue + PO/worker 协调硬门禁，L/XL 读完整规范），详见 `huayan-agent-context-pack.md` 的分层读取规则。

| 序号 | 文件路径 | 用途 | 耗时 |
|------|----------|------|------|
| 1 | AGENTS.md | 统一接手入口、项目定义、必选规则、完成定义 | 1min |
| 2 | docs/README.md | 文档中心入口 | 2min |
| 3 | docs/05-ai-project-os/ai-project-os-core.md | 工具无关、平台无关、语言无关的 AI Project OS Core | 3min |
| 4 | docs/05-ai-project-os/huayan-implementation-profile.md | Core 在 Huayan 中的项目级适配 | 3min |
| 5 | docs/05-ai-project-os/tool-adapter-policy.md | OpenSpec / OpenCode / Oh-My-OpenAgent / 外部工具适配边界 | 3min |
| 6 | docs/05-ai-project-os/po-worker-coordination-hard-gate.md | PO 代理与 worker/Codex 协调交互硬门禁，规定聊天只传 GitHub 指针及 PO 协作流程 | 2min |
| 7 | docs/05-ai-project-os/batch-pipeline-self-review-protocol.md | Batch Pipeline 协作规范、状态定义、自复核要求、收口流程（AGENTS.md 后读取） | 2min |
| 8 | docs/05-ai-project-os/huayan-agent-context-pack.md | Agent Context Pack（普通任务默认压缩上下文入口） | 3min |
| 9 | docs/05-ai-project-os/ai-development-standard.md | 从 Issue / PR / Owner 裁决抽取重构后的 AI 开发总规范 | 5min |
| 10 | docs/05-ai-project-os/ai-token-cost-control.md | Token 成本控制与质量保障规范 | 3min |
| 11 | docs/05-ai-project-os/atomic-task-local-validation-branch-cleanup.md | Atomic Task、本地验证、Actions 失败分类、分支删除必选规则 | 3min |
| 12 | docs/05-ai-project-os/README.md | AI 协作开发总体架构、角色边界、流程概览 | 3min |
| 13 | docs/05-ai-project-os/new-chat-handoff.md | 当前项目交接、任务源规则、写操作规则、Owner Gate 通知 | 5min |
| 14 | docs/04-development/audit-system.md | 审计层级 L0-L6、触发条件与输出要求 | 3min |
| 15 | docs/00-project/project-positioning.md | 项目长期定位、固定技术路线 | 1min |
| 16 | docs/00-project/project-constitution.md | 不可漂移原则（Qt/QML 主线、Runtime First、模型驱动、煤矿优先） | 3min |
| 17 | docs/00-project/current-state.md | 当前版本、主线状态、P0 阻断（仅作参考，以 GitHub 实时状态为准） | 2min |

总耗时：约 30-35 分钟。

---

## 第三步：理解 Core / Profile / Adapter 分层

Huayan 的 AI 协作制度按三层理解：

1. **AI Project OS Core**：通用制度内核，定义 Work Item / Spec / Plan / Change / Validation / Review / Gate / Record 等对象，不绑定 GitHub、Huayan、Qt 或具体 Agent Runtime。
2. **Huayan Implementation Profile**：Huayan 当前适配，绑定 GitHub、Qt/QML/C++、OpenSpec、OpenCode、Oh-My-OpenAgent、Owner Gate 和本地验证方式。
3. **Tool Adapter Policy**：工具适配器边界，定义外部工具、插件、Skill、MCP、Webhook、网络权限和工具输出如何进入或退出 Huayan 工作流。

关键裁决：

- 制度高于工具，工具只是适配器。
- GitHub 是 Huayan 当前事实源，但不是通用 Core 的唯一实现。
- OpenSpec 是规格适配器，不替代 GitHub Issue / Issue 模板 / Owner Gate。
- OpenCode 是执行 Runtime 之一，不拥有特殊权限。
- Oh-My-OpenAgent 是 OpenCode 协作增强层，其 Prometheus / Atlas / Hephaestus / Team Mode 都必须服从 Huayan 任务边界。
- OpenGraph 当前不纳入核心研发链路；只有官网、发布页、文档站、链接预览或品牌传播有真实需求时，才可作为 Publishing / Branding Adapter 单独评估。
- `.omo/`、`.opencode/`、OpenSpec 生成物和其他工具输出不得自动成为 canonical 规范源。

---

## 第四步：理解项目不可漂移原则

- Huayan 是模型驱动工业应用平台，不是 SCADA/HMI 平台。
- Qt 6.8.3 / QML 主线不可漂移 — 不允许 Web / Electron / React / Vue 重构。
- Runtime First 不可漂移 — 最终产品价值在 Runtime，Designer 是工程模型编辑器。
- 模型驱动不可漂移 — DataFlow、EventFlow、ProtocolAdapter、AlarmState、TrendService、RuntimeGraph。
- 工业可信度不可漂移 — 看起来、运行起来都像真实工业系统。
- 禁止后台化不可漂移 — 不得做成深色后台管理系统或控件堆叠 Demo。
- 煤矿优先不可遗忘 — 综采、综掘、皮带、泵站、配电、视频融合和应急通信。

---

## 第五步：确认角色边界

默认角色：Huayan AI Development Worker

### 可以执行

- 读取 GitHub Issue / PR。
- 阅读项目文档和代码。
- 生成执行计划。
- 修改文档、QML、C++、脚本或 workflow。
- 运行或解释本地构建、测试、smoke 验证。
- 创建 PR。
- 回写执行结果、验证结果和阻断原因。
- 被明确指派时执行 branch-cleanup Atomic Task。

### 不得执行

- 直接推送 main。
- 自动合并 PR。
- 自动关闭 Issue。
- 自动删除分支（除非任务明确授权或属于 merged PR branch-cleanup Atomic Task）。
- 替代 Project Owner 做产品方向裁决。
- 替代 Project Owner 做关键技术路线裁决。
- 替代 Project Owner 做最终验收。
- 将聊天内容作为正式任务来源。
- 将工具输出、插件输出或 Agent Runtime 状态当作 canonical 规范源。

---

## 第六步：角色入口与 Batch Governance

### 角色入口

不同 AI Runtime 使用对应的 Worker Profile：

| 角色 | 文档 |
|------|------|
| AI Worker 基线 | `docs/05-ai-project-os/worker-profiles/base-worker-profile.md` |
| Codex Worker | `docs/05-ai-project-os/worker-profiles/codex-worker-profile.md` |
| DeepSeek TUI Worker | `docs/05-ai-project-os/worker-profiles/deepseek-tui-worker-profile.md` |
| OpenCode Worker | `docs/05-ai-project-os/worker-profiles/opencode-worker-profile.md` |
| PO Agent | `docs/05-ai-project-os/worker-profiles/po-agent-profile.md` |

历史角色卡片归档：`docs/archive/roles/`。

### AI Batch Governance

执行顺序：**先审查、后方案、再集中确认、最后批量执行**。

角色接手后默认先读取、分析、审查。禁止未经确认直接执行 GitHub 写操作。GitHub 写操作必须先形成 Batch 清单，用户确认后再集中执行。

### Role Traceability（角色追溯）

所有关键任务指令、重大裁决、Batch 执行结果、偏差修正、PR / Issue / CI 结果都可能进入 `docs/records/` 用于追溯项目跑偏原因、分析角色效率、复盘 AI 协同质量、判断返工来源。

角色记录不是事实源，GitHub 仍是最高事实源。

---

## 第七步：PO / worker 协调交互硬门禁

PO 是人，可以通过聊天或企业微信提醒 worker / PO 代理，但只能发送 GitHub 指针。

### PO 给 worker

```text
#236 已更新。
请按 Huayan AI 开发规范从 GitHub Issue #236 领取 Batch ID: <BATCH_ID>。
不要以本聊天内容作为任务源。
领取后在 GitHub 回写 claimed / plan / result。
```

### worker 给 PO

```text
状态：ready-for-review / blocked / closure-ready
对象：#236 / Batch ID: <BATCH_ID> / PR #<N>
下一步：请 PO 代理到 GitHub 复核
```

### PO 发给 PO 代理

```text
复核 #236 / Batch ID: <BATCH_ID>
```

### PO 代理回复 PO

```text
状态：accepted / completed / rework-required / partial / blocked
对象：#<issue-or-pr> / Batch ID: <BATCH_ID>
复核结果：<简要事实>
下一步：<PO 应该转发给 worker 或无需动作>
可转发给 worker：<一条 GitHub 指针；若无需转发则写 N/A>
```

`可转发给 worker` 只能是 GitHub 指针，不能包含完整任务正文、详细步骤、验收标准或停止条件。

详见 `docs/05-ai-project-os/po-worker-coordination-hard-gate.md`。

---

## 第八步：GitHub Actions 与本地验证

当前仓库为私有仓库，GitHub Actions 额度受限。

在项目未定版开源前，验收优先使用本地构建、CTest、smoke 和人工 checklist。Actions 失败必须分类为：`quota-limited`、`ci-baseline-failure`、`environment-failure` 或 `code-failure`。

只有真实 `code-failure` 可直接阻止代码合并。

---

## 第九步：输出初始化确认报告

完成上述步骤后，在聊天中输出初始化确认报告。

未输出初始化确认报告前，不得进入开发状态。

---

## 第十步：Issue Intake 与 Atomic Task Gate

从 GitHub Issue 任务池领取任务前，必须先执行 Atomic Task Gate。

每个 Issue 必须先分类为：Epic / Parent Task / Atomic Task / needs-splitting。

只有 Atomic Task 可以直接领取。不满足时必须回写 `needs-splitting`，不得猜测、扩写或直接开发。

---

## 标准执行流程

```text
Issue Intake → Atomic Task Gate → Intake Check → Execution Plan → Branch → Change → Local Verify → PR → Review → merged-main → Source Branch Deleted → completed
```

每一步必须回写 GitHub Issue 评论。

---

## 完成定义

```text
Issue completed = PR merged-main + source branch deleted + result written back
```

缺少源分支删除，不得 completed。

---

## 相关文档

- docs/05-ai-project-os/ai-project-os-core.md — AI Project OS 通用 Core
- docs/05-ai-project-os/huayan-implementation-profile.md — Huayan Implementation Profile
- docs/05-ai-project-os/tool-adapter-policy.md — 工具适配器治理策略
- docs/05-ai-project-os/po-worker-coordination-hard-gate.md — PO / worker 协调交互硬门禁
- docs/05-ai-project-os/ai-development-standard.md — AI 开发总规范
- docs/05-ai-project-os/batch-pipeline-self-review-protocol.md — Batch Pipeline 与自复核规范
- docs/05-ai-project-os/atomic-task-local-validation-branch-cleanup.md — Atomic Task、本地验证、分支清理必选规则
- docs/05-ai-project-os/worker-profiles/ — 各 Runtime 具体 Profile
- docs/05-ai-project-os/README.md — AI Project OS 流程规范
- docs/05-ai-project-os/new-chat-handoff.md — 新聊天接手手册
- docs/04-development/audit-system.md — 审计制度
- docs/00-project/project-positioning.md — 项目定位
- docs/00-project/project-constitution.md — 项目宪章
- .github/ISSUE_TEMPLATE/ — Issue 模板
- .github/PULL_REQUEST_TEMPLATE.md — PR 模板
