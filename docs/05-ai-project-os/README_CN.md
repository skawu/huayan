# Huayan AI Project OS 目录索引

> Status: canonical
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-05-29
> Issue: #622、#624

本目录是 Huayan AI 协作工程的治理层，不是所有工具笔记、聊天总结、Worker 习惯和第三方实践的堆放区。

核心原则：

```text
先抽象制度，再挂工具适配器。
Core 定义制度。
Huayan Profile 定义项目适配。
Tool Adapter Policy 控制工具边界。
```

`AGENTS.md` 是 AI Agent 的唯一根入口。本目录是根入口背后的详细治理地图。

---

## 1. 必读顺序

新 Agent 接手 Huayan 时，必须按以下顺序读取：

1. `AGENTS.md`
2. `.agents/README.md`
3. `.agents/rules/`
4. `docs/05-ai-project-os/README.md` 或 `docs/05-ai-project-os/README_CN.md`
5. `docs/05-ai-project-os/agent-handoff-index.md`
6. `docs/05-ai-project-os/ai-project-os-core.md`
7. `docs/05-ai-project-os/huayan-implementation-profile.md`
8. `docs/05-ai-project-os/tool-adapter-policy.md`
9. 当前 GitHub Issue 或 PR

L / XL Token Budget 任务，再按任务范围读取下面的专项支撑协议。

---

## 2. Canonical 文档层级

| 层级 | 文件 | 状态 | 职责 |
|---|---|---|---|
| 根入口 | `AGENTS.md` | canonical | AI Agent 唯一根入口；不允许 `.ai-project` 等第二入口。 |
| 目录入口 | `docs/05-ai-project-os/README.md` / `README_CN.md` | canonical | 目录地图、阅读顺序、文件状态、收口策略。 |
| 接手索引 | `agent-handoff-index.md` | canonical | 新会话初始化与接手路径。 |
| Core | `ai-project-os-core.md` | canonical | 工具无关、平台无关、语言无关的 AI Project OS 抽象制度。 |
| Huayan Profile | `huayan-implementation-profile.md` | canonical | Huayan 对 Core 的项目级适配。 |
| Tool Adapter | `tool-adapter-policy.md` | canonical | OpenSpec、OpenCode、Oh-My-OpenAgent、Superpowers、MCP、hooks 等工具边界。 |
| 压缩上下文 | `huayan-agent-context-pack.md` | canonical-support | Agent 日常压缩上下文，必须服从 Core/Profile/Adapter。 |
| 新会话交接 | `new-chat-handoff.md` | canonical-support | 当前项目状态交接，不得覆盖 GitHub 或 AGENTS.md。 |

main 上不存在 canonical 文件 `docs/05-ai-project-os/ai-project-os.md`。后续不得再把它作为“AI 执行规则正文”引用。

---

## 3. 专项支撑协议

这些文件仍然有用，但地位低于 Core/Profile/Adapter。只有任务触发相关范围时才需要读取。

| 范围 | 文件 | 使用场景 |
|---|---|---|
| 开发标准 | `ai-development-standard.md`、`ai-development-standard-traceability.md` | 编码、PR、验证、追溯、交付。 |
| 批量工作与复核 | `batch-pipeline-self-review-protocol.md` | 多文件或批量 PR。 |
| Atomic Task / 分支生命周期 | `atomic-task-local-validation-branch-cleanup.md`、`worker-local-branch-hygiene.md` | 分支、验证、清理流程。 |
| Token 与标签治理 | `ai-token-cost-control.md`、`issue-token-budget-and-label-governance.md` | 任务拆分、Token Budget、Issue 标签治理。 |
| Owner Gate / 协同 | `po-worker-coordination-hard-gate.md`、`owner-gate-wecom-notify.md` | Owner Gate、PO-worker 边界、通知链路。 |
| 治理 / RFC | `governance.md`、`rfc-process.md` | 治理变更、提案、流程调整。 |
| 自动化 | `ai-engineering-automation.md` | CI、workflow、本地 runner、自动化设计。 |
| 会话记录 | `role-conversation-record-policy.md` | 角色交接与会话记录治理。 |

---

## 4. Worker Profiles

`worker-profiles/` 是运行时/角色适配层，不是治理核心。

当前包括：

- `worker-profiles/base-worker-profile.md`
- `worker-profiles/po-agent-profile.md`
- `worker-profiles/opencode-worker-profile.md`
- `worker-profiles/codex-worker-profile.md`
- `worker-profiles/deepseek-tui-worker-profile.md`

规则：

1. Worker Profile 可以定义运行时行为、命令习惯和角色边界。
2. Worker Profile 不得覆盖 `AGENTS.md`、Core、Huayan Profile、Tool Adapter Policy。
3. 工具专属 Profile 只能作为兼容/适配层。
4. 新增 Worker Profile 必须声明继承哪些 Core/Profile 规则。

---

## 5. Skills 与外部工具参考

`skills/` 下的文档是评估与治理记录。仓库可发现的共享 Skill 应放在 `.agents/skills/`。

OpenCode、OpenSpec、Oh-My-OpenAgent / OMO、Superpowers、Context7、grep_app、websearch、hooks、MCP 等外部参考可以研究，但进入 Huayan 必须经过 `tool-adapter-policy.md`。

默认策略：

| 能力 | 默认决策 |
|---|---|
| OpenSpec 式规格流程 | 允许作为受控 Adapter，但必须绑定 Issue/PR。 |
| OpenCode 执行运行时 | 允许作为执行 Adapter，不是事实源。 |
| Oh-My-OpenAgent 规划/执行模式 | 允许评估；高自治模式需要 Owner Gate。 |
| Superpowers 式 Skills | 允许参考；引入前必须做许可证、供应链、质量评估。 |
| Ultrawork / endless repair loop / ralph-loop 类自动修复 | 默认不允许；必须 Owner Gate。 |
| MCP / websearch / context provider / hooks | 默认不允许；必须 Owner Gate。 |
| 自动生成多级 AGENTS 文件 | 默认不允许；`AGENTS.md` 保持唯一根入口。 |

---

## 6. 收口策略

已识别治理残留影响当前 canonical 路径、活跃接手路径或完成审计口径时，必须在发现它的当前任务中解决。

不要把已知活跃路径问题留成空泛后续任务。只有当候选内容属于历史材料、不在当前执行链路上、迁移可能破坏追溯链接时，才允许另开 Atomic Task 处理。

满足以下任一条件的文档进入收口候选：

1. 重复 Core/Profile/Adapter 内容，但没有新的专项规则。
2. 引用不存在的 canonical 文件。
3. 把工具专属流程描述成项目治理制度。
4. 只记录历史状态，应该进入 audit 或 record。
5. 与 `AGENTS.md` 或 `.agents/` 冲突。

对于活跃路径文档，收口不是可选项：必须在关闭任务的同一个 PR 中修复、归档或显式标记为历史材料。

---

## 7. 防漂移规则

- 不新增 `.ai-project` 等第二项目根入口。
- 不把工具目录变成治理事实源。
- 不把 OpenSpec、OpenCode、OMO、Superpowers、MCP、hooks 或任何工具输出当成制度本身。
- 不绕过 GitHub Issue / PR 作为 Huayan 当前事实源。
- 不绕过 Owner Gate 处理产品方向、架构方向、安全边界、许可证、外部工具启用、MCP、凭据或 webhook 变化。
- 不因为 AI 工具链调整而让 Huayan 偏离 Qt/QML/C++/CMake 或 Runtime First。

---

## 8. 最小心智模型

```text
AGENTS.md
  ↓
.agents 规则
  ↓
AI Project OS 目录入口
  ↓
接手索引
  ↓
AI Project OS Core
  ↓
Huayan Implementation Profile
  ↓
Tool Adapter Policy
  ↓
Worker Profiles / Skills / Support Protocols
  ↓
GitHub Issue / PR 执行
```

目标不是收集更多工具，而是让 Huayan 的 AI 协作稳定、可审计、可复用，并且始终服务项目目标。
