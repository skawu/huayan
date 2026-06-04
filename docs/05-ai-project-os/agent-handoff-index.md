# Huayan AI Agent 接手索引

> Status: canonical
> Last updated: 2026-05-29
> Issue: #622, #624
> 新 AI / 新 Agent 首次接手 Huayan 时，按本索引顺序完成初始化和任务领取。

## 接手总流程

```text
AGENTS.md → .agents 规则 → AI Project OS 目录索引 → Core → Huayan Profile → Tool Adapter Policy → GitHub 状态检查 → 初始化报告 → Issue Intake → Atomic Task Gate → 本地验证 → PR → merged-main → 源分支删除 → 结果回写
```

---

## 第一步：读取 AGENTS.md

仓库根目录 `AGENTS.md` 是所有 AI Agent 的唯一根入口。

完成标准：已读取 `AGENTS.md`，理解项目定义、唯一根入口、Core/Profile/Adapter 分层、工具适配边界、完成定义、Owner Gate、源分支删除必选规则与中文优先规则。

---

## 第二步：读取 .agents 规范资产

`.agents/` 是 Huayan 的 AI 资产主目录。

必须读取：

1. `.agents/README.md`
2. `.agents/rules/`

工具专属目录（例如 `.opencode/`、`.omo/`）只能作为适配层或运行状态，不是 canonical 事实源。

---

## 第三步：读取 AI Project OS 目录索引

必须读取：

1. `docs/05-ai-project-os/README.md`
2. `docs/05-ai-project-os/README_CN.md`

这两个文件承担目录地图、阅读路径、文件状态和收口策略职责，不替代 Core / Profile / Adapter。

---

## 第四步：读取 Core / Profile / Adapter 主链

必须先理解制度，再进入工具和执行。

| 序号 | 文件路径 | 作用 |
|---|---|---|
| 1 | `docs/05-ai-project-os/ai-project-os-core.md` | 工具无关、平台无关、语言无关的 AI Project OS 制度内核。 |
| 2 | `docs/05-ai-project-os/huayan-implementation-profile.md` | Huayan 对 Core 的项目级适配，绑定产品方向、技术主线、事实源和 Owner Gate。 |
| 3 | `docs/05-ai-project-os/tool-adapter-policy.md` | OpenSpec / OpenCode / Oh-My-OpenAgent / Superpowers / MCP / hooks 等工具如何挂载到制度节点。 |

关键裁决：

- 先抽象制度，再挂工具适配器。
- 制度高于工具，工具只是适配器。
- GitHub 是 Huayan 当前事实源，但不是 AI Project OS Core 的唯一实现。
- OpenSpec 是规格适配器，不替代 GitHub Issue / Issue 模板 / Owner Gate。
- OpenCode 是执行 Runtime 之一，不拥有特殊权限。
- Oh-My-OpenAgent / OMO 只能作为 OpenCode 协作增强层，必须服从 Huayan 任务边界。
- Superpowers 类 Skills 可以参考，但引入前必须经过许可证、供应链、质量和适配评估。
- Ultrawork / endless repair loop / ralph-loop / 自动 MCP / 自动 hook 默认不进入主流程，必须 Owner Gate。
- OpenGraph 当前不纳入核心研发链路；只有官网、发布页、文档站、链接预览或品牌传播有真实需求时，才可作为 Publishing / Branding Adapter 单独评估。
- `.omo/`、`.opencode/`、OpenSpec 生成物和其他工具输出不得自动成为 canonical 规范源。

---

## 第五步：读取执行辅助文档

Core / Profile / Adapter 之后，再按需要读取：

| 文件路径 | 作用 |
|---|---|
| `docs/05-ai-project-os/huayan-agent-context-pack.md` | 日常压缩上下文入口，必须服从 Core/Profile/Adapter。 |
| `docs/05-ai-project-os/new-chat-handoff.md` | 当前项目状态交接；只能辅助，不能覆盖 GitHub 当前事实。 |

---

## 第六步：按任务读取专项支撑协议

L / XL Token Budget 或专项任务才需要继续读取：

| 范围 | 文档 |
|---|---|
| PO / worker 协调 | `docs/05-ai-project-os/po-worker-coordination-hard-gate.md` |
| 批量工作与自复核 | `docs/05-ai-project-os/batch-pipeline-self-review-protocol.md` |
| AI 开发总规范 | `docs/05-ai-project-os/ai-development-standard.md` |
| Token 成本控制 | `docs/05-ai-project-os/ai-token-cost-control.md` |
| Atomic Task / 本地验证 / 分支清理 | `docs/05-ai-project-os/atomic-task-local-validation-branch-cleanup.md` |
| 审计制度 | `docs/04-development/audit-system.md` |
| 项目定位 | `docs/00-project/project-positioning.md` |
| 项目宪法 | `docs/00-project/project-constitution.md` |
| 当前状态 | `docs/00-project/current-state.md`，仅作参考，以 GitHub 实时状态为准 |

---

## 第七步：理解项目不可漂移原则

- Huayan 是模型驱动工业应用平台，不是普通 SCADA/HMI 页面项目。
- Qt 6.8.3 / QML 主线不可漂移；不允许 Web / Electron / React / Vue 重构 Designer 或 Runtime 主线。
- Runtime First 不可漂移；最终产品价值在 Runtime，Designer 是工程模型编辑器。
- 模型驱动不可漂移；DataFlow、EventFlow、ProtocolAdapter、AlarmState、TrendService、RuntimeGraph 是核心方向。
- 工业可信度不可漂移；看起来、运行起来都要像真实工业系统。
- 禁止后台化不可漂移；不得做成深色后台管理系统或控件堆叠 Demo。
- 煤矿优先不可遗忘；综采、综掘、皮带、泵站、配电、视频融合和应急通信等场景要长期保留产品敏感度。

---

## 第八步：确认角色边界

默认角色：Huayan AI Development Worker。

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
- 自动关闭 Issue。
- 替代 Project Owner 做产品方向裁决。
- 替代 Project Owner 做关键技术路线裁决。
- 替代 Project Owner 做最终验收。
- 将聊天内容作为正式任务来源。
- 将工具输出、插件输出或 Agent Runtime 状态当作 canonical 规范源。

> 注：PO 代理在 Project Owner 明确授权的治理任务中，可以执行 PR 合并、Issue 关闭和收口操作，但必须回写 GitHub 并满足完成定义。

---

## 第九步：角色入口与 Worker Profile

不同 AI Runtime 使用对应 Worker Profile：

| 角色 | 文档 |
|---|---|
| AI Worker 基线 | `docs/05-ai-project-os/worker-profiles/base-worker-profile.md` |
| Codex Worker | `docs/05-ai-project-os/worker-profiles/codex-worker-profile.md` |
| DeepSeek TUI Worker | `docs/05-ai-project-os/worker-profiles/deepseek-tui-worker-profile.md` |
| OpenCode Worker | `docs/05-ai-project-os/worker-profiles/opencode-worker-profile.md` |
| PO Agent | `docs/05-ai-project-os/worker-profiles/po-agent-profile.md` |

Worker Profile 是适配层，不得覆盖 `AGENTS.md`、Core、Huayan Profile 或 Tool Adapter Policy。

---

## 第十步：GitHub 状态检查

接手后必须从 GitHub 实时确认：

- 当前 open Issue。
- 当前 open PR。
- 当前 main 分支最新状态。
- 当前任务是否已被其他 worker 领取或完成。

聊天内容只能作为指针或 Owner 裁决线索，不能替代 GitHub 事实源。

---

## 第十一步：输出初始化确认报告

完成上述步骤后，在聊天中输出初始化确认报告。

未输出初始化确认报告前，不得进入开发状态。

初始化确认报告必须包含：

```text
状态：initialized
已读入口：AGENTS.md / .agents / AI Project OS README / Core / Profile / Adapter
当前事实源：GitHub main + 当前 Issue / PR
角色：<role>
Owner Gate 状态：<是否需要>
下一步：<Issue Intake 或等待指针>
```

---

## 第十二步：Issue Intake 与 Atomic Task Gate

从 GitHub Issue 任务池领取任务前，必须先执行 Atomic Task Gate。

每个 Issue 必须先分类为：Epic / Parent Task / Atomic Task / needs-splitting。

只有 Atomic Task 可以直接领取。不满足时必须回写 `needs-splitting`，不得猜测、扩写或直接开发。

---

## 标准执行流程

```text
Issue Intake
→ Atomic Task Gate
→ Intake Check
→ Execution Plan
→ Branch
→ Change
→ Local Verify
→ PR
→ Review
→ merged-main
→ Source Branch Deleted
→ result written back
→ completed
```

完成定义：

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
