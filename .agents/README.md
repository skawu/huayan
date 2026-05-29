# Huayan AI Agent 资产目录

> 状态：规范
> 语言：中文（文件名/路径/命令/API 名称/许可证标识/代码块保留英文）
> 维护人：Project Owner
> 最后更新：2026-05-28

`.agents/` 是 Huayan **唯一规范**的 AI Agent 资产目录。

工具专用目录（`.opencode/`、`.claude/` 等）仅作为兼容层，不得作为事实源。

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

以仓库根目录 `AGENTS.md` 为起点，然后进入此目录获取详细规则和资产。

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
