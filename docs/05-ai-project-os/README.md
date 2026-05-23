# Huayan AI Project OS 开发流程规范

> Status: canonical
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/05-ai-project-os/README_CN.md
> Issue: #451

本文件保留 `docs/05-ai-project-os/` 当前 canonical 规范正文。Phase C-1 仅补齐目录入口，不改写既有 AI Project OS 规则语义。

## 1. 总则

Huayan AI Project OS 是 Huayan 项目的 AI 协作开发规范，用于统一 AI Agent、大模型、智能体、本地 AI 开发工具和自动化 Worker 参与项目开发时的角色边界、任务来源、执行流程、验证要求、PR 收口和负责人门禁。

Huayan 项目的 AI 开发流程以 GitHub 为事实源，以 Issue / PR 为任务与执行载体，以 Project Owner 为最终裁决角色，以 `merged-main` 为主线完成口径。

任意 AI Agent 接手 Huayan 项目时，必须首先读取仓库根目录：

```text
AGENTS.md
```

标准接手指令为：

```text
请打开 GitHub 仓库 skawu/huayan，先读取根目录 AGENTS.md，再读取 docs/05-ai-project-os/agent-handoff-index.md，按接手索引完成初始化、领取任务、执行开发、创建 PR、回写结果；除 Owner Gate 外不要打扰负责人。
```

---

## 2. AI Project OS 总体架构

```mermaid
flowchart TD
    Owner[Project Owner<br/>产品方向 / 关键决策 / 最终验收]
    GitHub[GitHub<br/>Issue / PR / CI / Docs / Audit]
    Agent[AI Agent / Worker<br/>DeepSeek TUI / Other Agent Runtime]
    Docs[Project Documents<br/>AGENTS / AI OS / Handoff / Dev Env]
    Issue[GitHub Issue<br/>任务池]
    Plan[Execution Plan<br/>执行计划]
    Branch[Feature Branch<br/>开发分支]
    Change[Code or Docs Change<br/>代码/文档修改]
    Verify[Local & CI Verification<br/>本地验证 / CI]
    PR[Pull Request<br/>PR 审查]
    Merge[merged-main<br/>合并主线]
    Cleanup[Branch Cleanup<br/>源分支删除或保留理由]
    Done[completed<br/>任务完成]

    Agent --> AGENTS[AGENTS.md]
    AGENTS --> Docs
    Docs --> Agent
    Agent --> Issue
    Issue --> Plan
    Plan --> Branch
    Branch --> Change
    Change --> Verify
    Verify --> PR
    PR --> Merge
    Merge --> Cleanup
    Cleanup --> Done
    Done --> GitHub

    Owner -.Owner Gate.-> GitHub
    GitHub -.Owner Gate Notice.-> Owner
```

---

## 3. 权威入口与文档层级

Huayan AI Project OS 使用分层文档结构。每类文档只承担一个职责。

```mermaid
flowchart TD
    A[AGENTS.md<br/>统一 AI 接手入口]
    I[docs/05-ai-project-os/agent-handoff-index.md<br/>统一接手索引]
    B[docs/05-ai-project-os/README.md<br/>AI 流程规范说明]
    C[docs/05-ai-project-os/ai-project-os.md<br/>AI 执行规则正文]
    D[docs/05-ai-project-os/new-chat-handoff.md<br/>当前项目状态交接]
    E[docs/04-development/deepseek-tui-development-environment.md<br/>DeepSeek TUI 开发环境 Profile]
    F[GitHub Issue / PR<br/>具体任务事实源]
    G[docs/archive/audits / docs/archive/records<br/>审计与过程记录]

    A --> I
    I --> B
    I --> C
    I --> D
    I --> E
    C --> F
    D --> F
    F --> G
```

### 3.0 `docs/05-ai-project-os/agent-handoff-index.md`

`agent-handoff-index.md` 是 AI Agent 接手后的统一接手索引。

新 AI 首次接手时应先读 `AGENTS.md`，然后就读接手索引。

接手索引列出：
- 必读文档清单与读取顺序。
- 不可漂移项目原则。
- 角色边界。
- 初始化报告格式。
- Issue Intake 与执行流程入口。

接手索引不替代 `docs/05-ai-project-os/README.md`、`ai-project-os.md` 或 `new-chat-handoff.md` 的详细内容，只做路标。

### 3.1 `AGENTS.md`

`AGENTS.md` 是任意 AI Agent 接手 Huayan 项目的统一入口。

它定义：

- 标准接手指令。
- 默认角色。
- 必读文档。
- 必须加载的 Skills。
- 标准执行流程。
- `completed` 定义。
- Owner Gate 触发条件。
- 聊天通知规则。

### 3.2 `docs/05-ai-project-os/README.md`

本文是 Huayan AI Project OS 的流程规范说明文档。

它定义：

- AI 协作开发总体架构。
- 文档层级。
- 角色边界。
- 标准开发流程。
- Owner Gate。
- completed Gate。
- 文档之间的职责关系。

### 3.3 `docs/05-ai-project-os/ai-project-os.md`

该文档是 AI 执行规则正文。

它固化：

- AI 执行硬规则。
- Skills 定义。
- DoD Gate。
- Owner Review Gate。
- Branch Lifecycle Gate。
- 禁止事项。
- 回写规则。

### 3.4 `docs/05-ai-project-os/new-chat-handoff.md`

该文档是当前项目状态交接文档。

它记录：

- 当前目标版本。
- 当前主线任务。
- 当前 open PR。
- 当前 blocked 项。
- 当前优先级。
- 当前允许与禁止事项。

### 3.5 `docs/04-development/deepseek-tui-development-environment.md`

该文档是 DeepSeek TUI 开发环境 Profile。

它定义：

- Windows 开发环境。
- Qt / CMake / Ninja / GitHub CLI 等工具链。
- DeepSeek TUI 安装与版本锁定。
- 本机操作者与 AI Agent 的分工。
- 本地验证命令。
- Issue 到 PR 的实际操作步骤。

### 3.6 `docs/05-ai-project-os/worker-profiles/README.md`

This index defines the minimal Huayan worker profile baseline by runtime and role. It is an index layer for worker identity, boundary, read order, and GitHub write-back behavior.

### 3.7 `docs/05-ai-project-os/skills/README.md`

This index defines the Huayan shared skill governance and mapping entry. The first repo-discoverable shared skills are stored under `.agents/skills/`.

---

## 4. AI Agent 角色体系

### 4.1 默认角色

Huayan 项目中的默认 AI 角色为：

```text
Huayan AI Development Worker
```

该角色是开发执行者，不是 Project Owner。

AI Development Worker 可以执行：

- 读取 GitHub Issue / PR。
- 阅读项目文档和代码。
- 生成执行计划。
- 修改文档、QML、C++、脚本或 workflow。
- 运行或解释构建、测试、smoke、ProductPipeline。
- 创建 PR。
- 回写执行结果、验证结果和阻断原因。

AI Development Worker 不得执行：

- 直接推送 `main`。
- 自动合并 PR。
- 自动关闭 Issue。
- 自动删除分支。
- 替代 Project Owner 做产品方向裁决。
- 替代 Project Owner 做关键技术路线裁决。
- 替代 Project Owner 做最终验收。
- 将聊天内容作为正式任务来源。

---

## 5. Project Owner 角色

Project Owner 是 Huayan 项目的最终裁决角色。

Project Owner 负责：

- 产品愿景与定位裁决。
- 目标版本裁决。
- 关键技术路线裁决。
- 高风险变更裁决。
- 发布阻塞裁决。
- 最终验收裁决。
- 是否合并关键 PR 的裁决。
- 是否保留长期分支的裁决。
- 是否允许范围变化的裁决。

Project Owner 通过 Owner Gate 参与项目，而不是参与普通执行过程。

---

## 6. AI Skills

AI Agent 接手 Huayan 项目时必须加载以下 Skills。

| Skill | 职责 |
|---|---|
| Project Context Skill | 理解 Huayan 愿景、Qt/QML 主线、本地优先、Runtime First、模型驱动、工业可信、煤矿优先 |
| Issue Intake Skill | 判断 GitHub Issue 是否可领取、是否完整、是否存在阻断 |
| Planning Skill | 生成执行计划、修改范围、不做范围、验证命令和风险判断 |
| Coding Skill | 执行代码、文档、脚本、workflow 修改 |
| Validation Skill | 运行或解释构建、CTest、smoke、ProductPipeline 和样例验证 |
| PR Skill | 创建 PR，写清关联 Issue、变更范围、不做范围、验证结果和风险 |
| Branch Lifecycle Skill | 确保 PR 合并后删除源分支，或写明保留理由 |
| Owner Gate Skill | 判断是否需要 Project Owner 裁决 |
| Audit Skill | 将计划、结果、验证、阻断和完成结论回写 GitHub |

这些 Skills 是项目能力要求，不绑定某一个外部插件。

---

## 7. AI 初始化流程

任意 AI Agent 接手项目后，必须先完成初始化。

```mermaid
flowchart TD
    A[Start<br/>新 AI 接手]
    B[Read AGENTS.md<br/>读取统一入口]
    C[Read AI Project OS Docs<br/>读取 AI 流程规范]
    D[Load Skills<br/>加载 Skills]
    E[Check Repo State<br/>确认仓库/分支/工作区状态]
    F[Read Current Handoff<br/>读取当前项目状态]
    G[Summarize Role Boundary<br/>确认角色边界]
    H[Output Initialization Report<br/>输出初始化确认]
    I[Ready for Issue Intake<br/>允许进入任务领取]

    A --> B --> C --> D --> E --> F --> G --> H --> I
```

初始化确认报告格式：

```text
## Huayan AI 初始化确认

- 当前仓库：
- 当前分支：
- 工作区状态：clean / dirty / unknown
- 已读取文档：
- 已加载 Skills：
- 当前角色：Huayan AI Development Worker
- 项目定位理解：
- 任务事实源：GitHub Issue / PR
- completed 定义：
- 当前 open Issue 概况：
- 当前 open PR 概况：
- 当前是否领取任务：否
- 初始化状态：initialized
```

未输出初始化确认报告前，AI 不得进入开发状态。

---

## 8. 标准开发流程

```mermaid
flowchart TD
    A[Issue Intake<br/>读取 GitHub Issue]
    B{Issue 是否可领取}
    C[Write Intake Check<br/>回写任务领取检查]
    D[Write Execution Plan<br/>回写执行计划]
    E[Create Branch<br/>创建分支]
    F[Modify Files<br/>修改文件]
    G[Local Verification<br/>本地验证]
    H{验证是否通过}
    I[Create PR<br/>创建 PR]
    J[CI / Review<br/>CI 与审查]
    K{Owner Gate?}
    L[Project Owner Decision<br/>负责人裁决]
    M[Merge to main<br/>merged-main]
    N[Branch Cleanup<br/>删除源分支或写明保留理由]
    O[Write Completed Result<br/>回写 completed]
    Stop[blocked / partial]

    A --> B
    B -- No --> C
    C --> Stop
    B -- Yes --> D
    D --> E --> F --> G --> H
    H -- No --> Stop
    H -- Yes --> I --> J --> K
    K -- Yes --> L --> J
    K -- No --> M --> N --> O
```

---

## 9. 任务领取规则

AI 只能从 GitHub Issue 领取任务。

可领取 Issue 必须满足：

- Issue 为 open。
- 具有 priority 标签。
- 具有 target 标签。
- 具有 area 标签。
- 具有 type 标签。
- 具有 epic 标签。
- 具有明确验收标准。
- 无 Project Owner 暂停指令。
- 无未处理 Owner Gate。
- 无同一任务的 open PR 正在处理。

领取前必须回写任务领取检查：

```text
## AI 任务领取检查

- Issue：#<number>
- 是否 open：
- 标签是否完整：
- 验收标准是否明确：
- 是否已有 open PR：
- 是否需要 Owner Gate：
- 结论：可领取 / blocked
```

Issue 不满足条件时，AI 只能回写 blocked，不得直接开发。

---

## 10. 执行计划规则

AI 修改任何文件前，必须先向 Issue 回写执行计划。

执行计划格式：

```text
## AI 执行计划

- 任务来源：#<number>
- 执行角色：Huayan AI Development Worker
- 当前状态：planning
- 目标版本：
- 关联 Epic：
- 计划修改文件：
- 不做范围：
- 本地验证命令：
- 预计分支：
- 是否修改业务代码：是/否
- 是否影响 V1.0.0.0：是/否
- 是否需要 Project Owner 裁决：是/否
```

计划未回写前，不得修改文件。

---

## 11. 分支规则

所有开发必须基于最新 `main` 创建分支。

允许的分支前缀：

| 类型 | 前缀 |
|---|---|
| 新功能 | `feature/` |
| 修复 | `fix/` |
| 文档 | `docs/` |
| 测试 | `test/` |
| 构建 | `build/` |
| 普通维护 | `chore/` |

分支必须关联 Issue。
禁止无 Issue 分支。
禁止长期保留无理由分支。

---

## 12. 修改规则

AI 修改文件必须遵守：

- 变更范围必须与 Issue 一致。
- 不得混入无关修改。
- 文档任务不得顺手修改业务代码。
- 业务任务不得顺手扩展治理流程。
- workflow 变更必须说明权限边界。
- 涉及产品方向或关键技术路线时必须触发 Owner Gate。
- 涉及大范围重构时必须触发 Owner Gate。

---

## 13. 验证规则

AI 必须根据变更类型执行验证。

| 变更类型 | 最小验证 |
|---|---|
| 文档 | `git diff --check`，文本编码检查 |
| Python 脚本 | `python -m py_compile`，`--help` |
| workflow | YAML 结构检查，权限检查 |
| QML / C++ | 项目统一构建入口，必要时 CTest |
| Designer / Runtime | smoke 或 Issue 指定验收 |
| 样例工程 | Runtime 加载与样例验证 |

验证失败时，不得声明 completed。

---

## 14. PR 规则

所有变更必须通过 PR。

PR 必须包含：

```text
关联 Issue：Refs #<number>
执行角色：
变更范围：
不做范围：
验证命令：
验证结果：
是否需要 Project Owner 裁决：是/否
是否修改业务代码：是/否
是否影响 V1.0.0.0：是/否
源分支收口计划：merge 后删除 / 保留理由
```

PR 未合并前，对应 Issue 不得声明 completed。

---

## 15. Owner Gate

以下情况必须触发 Owner Gate：

- 产品定位变化。
- 目标版本变化。
- 关键技术路线变化。
- 大范围重构。
- workflow 权限变化。
- 凭据、Webhook、Token、通知链路相关变更。
- 发布阻塞。
- 最终验收。
- 删除分支或关闭大量 Issue。
- AI 执行范围超出原 Issue。

Owner Gate 触发后，AI 必须停止自治执行并回写 GitHub。

---

## 16. completed Gate

Huayan 项目的完成定义为：

```text
Issue completed = PR merged-main + source branch deleted or keep reason written
```

AI 只能在以下条件全部满足后声明 completed：

- PR 已 merged-main。
- Issue 验收标准已逐条回应。
- 验证结果已回写。
- 源分支已删除，或保留理由已写明。
- 无未处理 Owner Gate。
- Project Owner 未要求返工。

否则只能使用以下状态：

```text
initialized
planning
in-progress
blocked
partial
ready-for-review
```

---

## 17. 回写规则

执行结果必须写回 GitHub。

标准回写格式：

```text
## AI 执行结果

- 任务来源：#<number>
- 执行状态：initialized / planning / in-progress / blocked / partial / ready-for-review / completed
- 分支：
- PR：
- 修改范围：
- 验证命令：
- 验证结果：
- 源分支处理：
- 是否需要 Project Owner 裁决：是/否
- 下一步：
```

聊天中只允许极简通知：

```text
#<Issue> ready，请 Project Owner 到 GitHub 查看。
#<Issue> blocked，请 Project Owner 到 GitHub 查看阻断原因。
#<PR> ready for review，请 Project Owner 到 GitHub 审核。
```

---

## 18. DeepSeek TUI Profile

DeepSeek TUI 是 Huayan 当前推荐的低成本本地 AI 开发执行环境。

DeepSeek TUI 必须服从本文定义的 AI Project OS 流程。

DeepSeek TUI 的环境配置、版本锁定、本机操作者与 AI 分工、验证命令由以下文档负责：

```text
docs/04-development/deepseek-tui-development-environment.md
```

DeepSeek TUI 不拥有特殊权限，不得绕过 `AGENTS.md`、Issue、PR、Owner Gate 或 completed Gate。

---

## 19. 过程记录

过程记录、审计报告、执行日志归档于：

```text
docs/archive/audits/
docs/archive/records/
```

过程记录必须明确日期、对象、执行状态和事实来源。

过程记录不得替代正式规范。

---

## 20. 规范变更

本文为 Huayan AI Project OS 的正式流程规范。

修改本文必须：

- 通过 GitHub Issue。
- 通过 PR。
- 说明变更原因。
- 说明是否影响 AI 接手流程。
- 经 Project Owner 审核后合并。

Issue 评论、聊天内容、临时说明不得覆盖本文。
