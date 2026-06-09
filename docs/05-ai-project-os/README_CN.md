# Huayan AI Project OS 目录索引

> Status: canonical
> Language: CN
> Maintainer: Project Owner
<<<<<<< HEAD
> Last updated: 2026-06-01
<<<<<<< HEAD
> Issue: #622、#624、#632、#634、#638
=======
> Issue: #622、#624、#632、#634
>>>>>>> origin/docs/tool-adapter-playbook-codegraph
=======
> Last updated: 2026-05-30
> Issue: #622、#624、#632
>>>>>>> origin/docs/tool-adapter-registry-3

本目录是 Huayan AI 协作工程的治理层，不是所有工具笔记、聊天总结、Worker 习惯和第三方实践的堆放区。

核心原则：

```text
先抽象制度，再挂工具适配器。
Core 定义工具无关的治理制度。
Huayan Profile 定义 Huayan 对制度的项目适配。
<<<<<<< HEAD
Standard C++ Backend Architecture 定义 Huayan 后台业务 / 服务分层。
Tool Adapter Policy 定义工具适配边界。
Tool Adapter Registry 把具体工具挂载到 Core 节点。
Tool Adapter Operation Playbook 说明 Agent 在实际任务中如何选择适配器。
=======
Tool Adapter Policy 定义工具适配边界。
Tool Adapter Registry 把具体工具挂载到 Core 节点。
>>>>>>> origin/docs/tool-adapter-registry-3
```

`AGENTS.md` 是 AI Agent 的唯一根入口。本目录是根入口背后的详细治理地图。

---

## 1. 必读顺序

新 Agent 接手 Huayan 时，必须按以下顺序读取：

1. `AGENTS.md`
2. `.agents/README.md`
3. `.agents/rules/`
4. `docs/05-ai-project-os/README.md` 或 `docs/05-ai-project-os/README_CN.md`
5. `docs/05-ai-project-os/ai-project-os-core.md`
6. `docs/05-ai-project-os/huayan-implementation-profile.md`
7. `docs/05-ai-project-os/tool-adapter-policy.md`
8. `docs/05-ai-project-os/tool-adapter-registry.md`
<<<<<<< HEAD
9. `docs/05-ai-project-os/tool-adapter-operation-playbook.md`
10. `docs/05-ai-project-os/agent-handoff-index.md`
11. 当前 GitHub Issue 或 PR
=======
9. `docs/05-ai-project-os/agent-handoff-index.md`
10. 当前 GitHub Issue 或 PR
>>>>>>> origin/docs/tool-adapter-registry-3

L / XL Token Budget 任务，再按任务范围读取下面的专项支撑协议。
涉及标准 C++ 后台业务、领域模型、Runtime 核心、协议适配、数据源、ProjectDocument 深层模型或 CMake 模块边界的任务，必须同时读取 `docs/05-ai-project-os/standard-cpp-backend-architecture.md`。

---

## 2. Canonical 文档层级

| 层级 | 文件 | 状态 | 职责 |
|---|---|---|---|
| 根入口 | `AGENTS.md` | canonical | AI Agent 唯一根入口；不允许 `.ai-project` 等第二入口。 |
| 目录入口 | `docs/05-ai-project-os/README.md` / `README_CN.md` | canonical | 目录地图、阅读顺序、文件状态、收口策略。 |
| Core | `ai-project-os-core.md` | canonical | 工具无关、平台无关、语言无关的治理制度。 |
| Huayan Profile | `huayan-implementation-profile.md` | canonical | Huayan 对 Core 的项目级适配。 |
<<<<<<< HEAD
| Standard C++ Backend Architecture | `standard-cpp-backend-architecture.md` | canonical-draft | 标准 C++ 后台业务 / 服务分层、QML 边界、依赖方向、Runtime / ProjectDocument 边界。 |
| Tool Adapter Policy | `tool-adapter-policy.md` | canonical | OpenSpec、OpenCode、Oh-My-OpenAgent、Superpowers、MCP、hooks 等工具边界。 |
| Tool Adapter Registry | `tool-adapter-registry.md` | canonical-draft | 当前具体工具到 Core 节点的挂载关系和保护边界。 |
| Tool Adapter Operation Playbook | `tool-adapter-operation-playbook.md` | canonical-draft | 任务类型到适配器的选择规则，包括 CodeGraph 候选适配处理。 |
=======
| Tool Adapter Policy | `tool-adapter-policy.md` | canonical | OpenSpec、OpenCode、Oh-My-OpenAgent、Superpowers、MCP、hooks 等工具边界。 |
| Tool Adapter Registry | `tool-adapter-registry.md` | canonical-draft | 当前具体工具到 Core 节点的挂载关系和保护边界。 |
>>>>>>> origin/docs/tool-adapter-registry-3
| 接手索引 | `agent-handoff-index.md` | canonical | 新会话初始化与接手路径，必须继承 Core/Profile/Adapter。 |
| 压缩上下文 | `huayan-agent-context-pack.md` | canonical-support | Agent 日常压缩上下文，必须服从 Core/Profile/Adapter。 |
| 新会话交接 | `new-chat-handoff.md` | canonical-support | 当前项目状态交接，不得覆盖 GitHub 或 AGENTS.md。 |

main 上不存在 canonical 文件 `docs/05-ai-project-os/ai-project-os.md`。后续不得再把它作为“AI 执行规则正文”引用。

---

## 3. Core / Profile / Adapter 契约

| 契约 | 含义 |
|---|---|
| Core 先行 | 先定义 Work Item、Spec、Plan、Change、Validation、Review、Gate、Record，再选择工具。 |
| Profile 第二 | 把 Core 绑定到 Huayan 产品方向、仓库事实、技术栈、工作流和 Owner Gate。 |
<<<<<<< HEAD
| 后台架构作为项目约束 | 对后台业务、领域模型、Runtime 工作，先应用标准 C++ 后台业务 / 服务分层，再选择适配器。 |
| Adapter Policy 第三 | 定义哪些工具可以挂载，以及在什么边界下挂载。 |
| Adapter Registry 第四 | 把具体工具登记到 Core 节点、输出位置、Gate 和降级方案上。 |
| Adapter Playbook 第五 | 说明各类任务应该选择哪个适配器，以及输出必须回写到哪里。 |
=======
| Adapter Policy 第三 | 定义哪些工具可以挂载，以及在什么边界下挂载。 |
| Adapter Registry 第四 | 把具体工具登记到 Core 节点、输出位置、Gate 和降级方案上。 |
>>>>>>> origin/docs/tool-adapter-registry-3
| Execution 最后 | Worker Profile、Skill、运行命令和 PR 流程执行制度，但不定义制度。 |

工具可以实现节点，但不能拥有节点。

---

## 4. 专项支撑协议

这些文件仍然有用，但地位低于 Core/Profile/Adapter。只有任务触发相关范围时才需要读取。

| 范围 | 文件 | 使用场景 |
|---|---|---|
| 标准 C++ 后台架构 | `standard-cpp-backend-architecture.md` | 后台业务、领域模型、Runtime 核心、协议/数据源边界、ProjectDocument 深层模型、CMake 模块边界或 QML 业务泄漏。 |
| 开发标准 | `ai-development-standard.md`、`ai-development-standard-traceability.md` | 编码、PR、验证、追溯、交付。 |
| 批量工作与复核 | `batch-pipeline-self-review-protocol.md` | 多文件或批量 PR。 |
| Atomic Task / 分支生命周期 | `atomic-task-local-validation-branch-cleanup.md`、`worker-local-branch-hygiene.md` | 分支、验证、清理流程。 |
| Token 与标签治理 | `ai-token-cost-control.md`、`issue-token-budget-and-label-governance.md` | 任务拆分、Token Budget、Issue 标签治理。 |
| Owner Gate / 协同 | `po-worker-coordination-hard-gate.md`、`owner-gate-wecom-notify.md` | Owner Gate、PO-worker 边界、通知链路。 |
| 治理 / RFC | `governance.md`、`rfc-process.md` | 治理变更、提案、流程调整。 |
| 自动化 | `ai-engineering-automation.md` | CI、workflow、本地 runner、自动化设计。 |
| 会话记录 | `role-conversation-record-policy.md` | 角色交接与会话记录治理。 |

---

## 5. Worker Profiles

`worker-profiles/` 是运行时/角色适配层，不是治理核心。

当前包括：

- `worker-profiles/base-worker-profile.md`
- `worker-profiles/po-agent-profile.md`
- `worker-profiles/opencode-worker-profile.md`
- `worker-profiles/codex-worker-profile.md`
- `worker-profiles/deepseek-tui-worker-profile.md`

<<<<<<< HEAD
<<<<<<< HEAD
Worker Profile 不得覆盖 `AGENTS.md`、Core、Huayan Profile、Standard C++ Backend Architecture、Tool Adapter Policy、Tool Adapter Registry 或 Tool Adapter Operation Playbook。
=======
Worker Profile 不得覆盖 `AGENTS.md`、Core、Huayan Profile、Tool Adapter Policy、Tool Adapter Registry 或 Tool Adapter Operation Playbook。
>>>>>>> origin/docs/tool-adapter-playbook-codegraph
=======
Worker Profile 不得覆盖 `AGENTS.md`、Core、Huayan Profile、Tool Adapter Policy 或 Tool Adapter Registry。
>>>>>>> origin/docs/tool-adapter-registry-3

---

## 6. 防漂移规则

- 不新增 `.ai-project` 等第二项目根入口。
- 不把工具目录变成治理事实源。
- 不把 OpenSpec、OpenCode、OMO、Superpowers、CodeGraph、MCP、hooks 或任何工具输出当成制度本身。
- 不绕过 GitHub Issue / PR 作为 Huayan 当前事实源。
- 不绕过 Owner Gate 处理产品方向、架构方向、安全边界、许可证、外部工具启用、MCP、凭据或 webhook 变化。
- 不因为 AI 工具链调整而让 Huayan 偏离 Qt/QML + 标准 C++ 后台业务 / 领域运行时 + CMake 或 Runtime First。
- 不把后台业务逻辑推入 QML / UI 胶水层或临时脚本。

---

## 7. 最小心智模型

```text
AGENTS.md
  ↓
AI Project OS 目录入口
  ↓
AI Project OS Core
  ↓
Huayan Implementation Profile
  ↓
Standard C++ Backend Architecture
  ↓
Tool Adapter Policy
  ↓
Tool Adapter Registry
  ↓
<<<<<<< HEAD
Tool Adapter Operation Playbook
  ↓
=======
>>>>>>> origin/docs/tool-adapter-registry-3
接手索引 / Worker Profiles / Skills / 专项协议
  ↓
GitHub Issue / PR 执行
```

目标不是收集更多工具，而是让 Huayan 的 AI 协作稳定、可审计、可复用，并且始终服务项目目标。
