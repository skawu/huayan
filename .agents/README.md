# Huayan AI Agent 资产目录

> 状态：规范
> 语言：中文（文件名/路径/命令/API 名称/许可证标识/代码块保留英文）
> 维护人：Project Owner
> 最后更新：2026-06-15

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

## Skills 治理入口

Skills 的准入、状态、风险等级、Owner Gate 和外部引用边界由以下文件治理：

- `docs/05-ai-project-os/skills/skill-governance-standard.md`
- `docs/05-ai-project-os/skills/skills-registry.md`

`.agents/README.md` 保留 Skills 快速索引；Registry 负责结构化治理清单。两者必须保持一致。

## Skills 索引（共 31 个）

| Skill | Category | 描述 |
|-------|----------|------|
| atomic-task-gate | Planning | Atomic Task Gate 判定 |
| audit | Governance | 审计 AI Agent 输出 |
| branch-cleanup | Governance | 删除已合并 PR 的源分支 |
| branch-lifecycle | Workflow | 管理分支创建、同步和清理 |
| code-review | Review | 系统化代码和 PR 复核 |
| coding | Core | 按项目约定实现 C++20/QML 代码 |
| context-pruning | Utility | 优化上下文选择 |
| debug-radar | Debug | C++ 和 QML 运行时调试 |
| docs-migration | Migration | 执行窄范围文档迁移 |
| docs-whisperer | Review | 文档清晰度和准确性复核 |
| git-commit | Core | 生成一致的 git commit |
| issue-gardener | Workflow | 维护 Issue 标签和状态 |
| issue-splitter | Planning | 将大 Issue 拆成 Atomic Task |
| issue-triage | Planning | 接手前分流 Issue |
| light-omo-workflow | Workflow | 执行轻量 OpenSpec + OpenCode + OMO 工作流 |
| local-validation | Core | 运行局部验证 |
| omo-review | Review | 使用 OMO 复核角色进行受控 PR 复核 |
| opencode-execution | Core | 在 Issue 范围内执行 OpenCode 修改 |
| owner-gate | Governance | 执行 Owner Gate 审查 |
| planning | Planning | 分解任务和制定计划 |
| pr | Workflow | 管理 PR 生命周期 |
| pr-narrator | Workflow | 生成 PR 描述 |
| qt-cmake-qml-debug | Debug | Qt/CMake/QML 调试 |
| release-executor | Workflow | 执行发布流程 |
| repo-cartographer | Utility | 映射仓库结构 |
| retrospective-bot | Workflow | 复盘协助 |
| screen-recording | Utility | 录制技术屏幕 |
| screenshot-capture | Utility | 截图采集 |
| spec-aligner | Review | 规格与实现对齐 |
| ui-ux-pro-max | Design | 工业 Qt QML UI/UX 设计 |
| validation | Core | 执行范围内验证 |
