# Huayan AI Agent 资产目录

> 状态：规范
> 语言：中文（文件名/路径/命令/API 名称/许可证标识/代码块保留英文）
> 维护人：Project Owner
> 最后更新：2026-05-29

`.agents/` 是 Huayan **唯一规范**的 AI Agent 资产目录。

它不是 AI Project OS 制度本体，而是制度落地所需的规则、技能、命令模板和示例资产目录。

工具专用目录（`.opencode/`、`.claude/` 等）仅作为兼容层，不得作为事实源。

## 继承关系

`.agents/` 必须继承以下主链，不得覆盖或替代：

```text
AGENTS.md
  → docs/05-ai-project-os/README.md / README_CN.md
  → docs/05-ai-project-os/ai-project-os-core.md
  → docs/05-ai-project-os/huayan-implementation-profile.md
  → docs/05-ai-project-os/tool-adapter-policy.md
```

含义：

- `rules/` 是规则资产，不是第二套制度源头。
- `skills/` 是可复用执行技能，不是任务事实源。
- `commands/` 是命令模板，不得绕过 GitHub Issue / PR。
- `external/` 是外部 Skill / Plugin 评估记录，不代表默认启用。
- 任何工具适配、外部 Skill、MCP、Webhook 或自动化能力，都必须服从 `tool-adapter-policy.md`。

## 目录结构

```
.agents/
  README.md            本文件
  rules/               按领域划分的项目规则
  skills/              可复用的任务技能（SKILL.md）
  commands/            命令模板
  templates/           模板文件
  examples/            使用示例
  external/            外部 Skill / Plugin 评估记录
  scripts/             兼容同步脚本
```

## 入口

以仓库根目录 `AGENTS.md` 为起点，然后按 AI Project OS 制度主链读取 Core / Huayan Profile / Tool Adapter Policy，最后进入此目录获取详细规则和资产。

## Skills 索引（共 30 个）

| Skill | Category | 描述 |
|-------|----------|------|
| audit | Governance | Audit AI Agent outputs for traceability and compliance |
| branch-cleanup | Governance | Delete merged PR source branches with verification |
| branch-lifecycle | Workflow | Manage branch creation, sync, and cleanup |
| ci-workflow-review | Review | Review CI/CD workflow correctness and regression risk |
| code-review | Review | Systematic code review for correctness and security |
| coding | Core | Implement C++20/QML code following project conventions |
| context-pruning | Utility | Optimize LLM context by selecting essential information |
| debug-radar | Debug | Systematic C++ and QML runtime debugging |
| docs-migration | Migration | Execute narrow documentation migration tasks |
| docs-whisperer | Review | Review docs for clarity, accuracy, and completeness |
| git-commit | Core | Craft consistent git commits following conventions |
| issue-gardener | Workflow | Maintain GitHub Issue hygiene (labels, milestones) |
| issue-splitter | Planning | Split large Issues into atomic sub-tasks |
| issue-triage | Planning | Triage Issues for atomic-task readiness |
| local-validation | Core | Run targeted build/test/encoding validation |
| owner-gate | Governance | Apply security and policy gate approvals |
| planning | Planning | Decompose tasks into executable action plans |
| pr | Workflow | Manage PR lifecycle from creation to merge |
| pr-narrator | Workflow | Create comprehensive PR descriptions |
| pr-review | Review | Review PRs for scope and regression risk |
| qt-cmake-qml-debug | Debug | Debug Qt/CMake/QML build and runtime issues |
| release-executor | Workflow | Execute release process (version, changelog, tag) |
| repo-cartographer | Utility | Map and document repository architecture |
| retrospective-bot | Workflow | Facilitate retrospectives |
| screen-recording | Utility | Record technical screen recordings |
| screenshot-capture | Utility | Capture precise UI screenshots |
| security-buddy | Review | Review code for security vulnerabilities |
| spec-aligner | Review | Align implementation with specifications |
| ui-ux-pro-max | Design | UI/UX design for industrial Qt QML interfaces |
| validation | Core | Run validation for scoped changes |
