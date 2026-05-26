# Huayan Agent 开发辅助技能评估

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Source Issue: #576
> Last updated: 2026-05-26
> 关联：#566、#571

本文档定义 Huayan 如何评估、准入、分类和治理 Agent 开发辅助技能。

Agent 开发辅助技能是可复用的流程定义，帮助 worker 进行规划、审查、测试、简化、设计、构建工具或生成审查工件。它们不是 Huayan 业务技能，不得替代 GitHub Issue / PR 工作流、worker profile、AI Project OS 规则、本地验证或 Owner Gate。

## 范围

本策略涵盖 AI worker 在项目执行期间使用的辅助技能，包括本地技能、仓库可发现共享技能、市场技能和外部技能仓库。

本策略不批准任何外部技能的直接安装、启用或复制。每个外部技能仍需单独的 GitHub Issue、PR 和以下准入检查。

## 当前事实源

| 事实 | 当前来源 |
|------|----------|
| 任务源 | GitHub Issue / PR |
| Worker 权限 | `AGENTS.md`、worker profiles、AI Project OS 文档 |
| 可复用 Huayan 任务流程 | `.agents/skills/` |
| 技能治理索引 | `docs/05-ai-project-os/skills/README.md` |
| 外部候选事实 | 上游仓库元数据、许可证、源代码树、经过审查的文档 |

归档记录、旧聊天记录和第三方 README 声明不是当前 Huayan 任务事实。

## 准入分类

| 分类 | Worker 使用 | Owner Gate | 复制第三方内容到仓库 | 外部工具/网络/MCP | 可修改 Huayan 代码/文档/设计资产 |
|------|------------|------------|---------------------|------------------|------------------------------|
| `approved` | 匹配任务可自由使用 | 不需要，除非特定任务触发 Owner Gate | 不允许，除非单独批准 | 仅当任务和环境已允许时 | 仅限当前 Issue 和 PR 范围内 |
| `conditional` | 仅在列出的约束条件下允许 | 当技能可能改变架构、工作流、外部工具、凭据、MCP 或广泛设计方向时需要 | 默认不允许 | 有条件；须在 Issue/PR 中声明并验证 | 有条件；仅限当前 Issue 范围内 |
| `reference-only` | 可阅读以获取思路或风险审查 | 在采纳或转化为 Huayan 技能前需要 | 不允许 | 不允许直接执行 | 不允许直接修改 |
| `rejected` | 不允许 | Owner 可通过新 Issue 后续重新开放 | 不允许 | 不允许 | 不允许 |

## 基线准入检查清单

在辅助技能可超越 `reference-only` 之前，PR 必须记录：

| 检查项 | 所需证据 |
|--------|----------|
| 许可证 | SPDX 许可证或明确许可，以及与 Huayan 仓库使用的兼容性 |
| 来源 | 上游 URL、提交或版本号、是否复制了内容 |
| 供应链 | 运行时语言、包管理器、脚本、网络调用、生成文件、安装路径 |
| 安全性 | 是否可以执行 shell 命令、访问凭据、调用 MCP 服务器、写到仓库外部或回传数据 |
| 可维护性 | 上游活跃度、公开 Issue 水平、版本管理、Huayan 能否维护分支或适配器 |
| 适配度 | 明确映射到 Huayan 模型驱动工业应用平台、Qt 6/QML/C++ 工作流、文档治理和 GitHub Issue/PR 工作流 |
| 边界 | 明确允许用途、禁止用途、验证命令和 Owner Gate 触发条件 |

任何证据缺失，将技能分类为 `reference-only` 或 `conditional`，而非 `approved`。

## 候选技能评估

| 技能 | 主要用途 | 初始分类 | Owner Gate | 边界 |
|------|---------|----------|------------|------|
| Planning with Files | 文件感知规划、限定上下文、避免聊天历史漂移 | `approved` | 不需要，除非结果导致任务范围扩大 | 必须引用 GitHub Issue/PR 和当前文件；不可替代任务接收 |
| Superpowers | 广泛生产力增强和通用 Agent 行为 | `reference-only` | 采纳前需要 | 太广泛，默认不可使用；需分解为更窄的 Huayan 技能后才能准入 |
| Code Review | PR 审查、范围合规、回归风险、Qt/QML/C++ 和文档审查支持 | `approved` | 日常审查不需要；若审查提出范围或策略变更则需要 | 仅限审查结论；不授权直接合并、关闭或分支删除 |
| Webapp Testing | 文档站点、Web 原型或本地 Web UI 的浏览器测试 | `conditional` | 如果改变测试工具、网络行为或 CI 则需要 | 不是 Qt 桌面验证的替代品；不得声称覆盖 Runtime/Designer 除非明确测试 |
| Code Simplifier | 减少意外复杂性和过度工程 | `conditional` | 共享架构或大规模重构需要 | 可建议简化；实现仍需 Atomic Task 和本地验证 |
| UI UX Pro Max | UI/UX 构思和高保真设计评论 | `conditional` | 采纳、外部安装或产品设计基线变更需要 | 必须适配工业软件、Qt/QML 可行性、可编辑设计资产和 Huayan 视觉基线；无营销页面偏见 |
| MCP Builder | MCP 服务设计和工具集成规划 | `conditional` | 实现或启用前始终需要 | 无 MCP 服务、凭据、webhook 或工具权限变更，除非有单独的 Atomic Task 和 Owner Gate |
| Ralph Loop | 实施-验证-修复迭代和测试驱动循环 | `conditional` | 如果改变工作流、CI 或长期运行自动化则需要 | 仅当验证命令明确时有用；不得循环超出 Issue 范围 |
| PPTX | 审查幻灯片、项目摘要、发布或产品演示 | `conditional` | 面向外部、投资者、客户或发布网关的材料需要 | 演示内容必须引用当前 GitHub/docs 事实；不得成为任务源 |
| Skill Creator | Huayan 自有技能创建、模板和审查流程 | `conditional` | 新的仓库级共享技能或技能发现路径变更需要 | 必须创建最小化、任务导向的技能；不是业务功能目录 |

## `ui-ux-pro-max-skill` 外部候选审查

候选仓库：

```text
https://github.com/nextlevelbuilder/ui-ux-pro-max-skill
```

2026-05-25 观察到的上游事实：

| 领域 | 发现 |
|------|------|
| 可见性 | 公开 GitHub 仓库 |
| 许可证 | GitHub 许可证元数据和仓库 `LICENSE` 报告为 MIT |
| 主要语言 | GitHub 语言元数据报告：Python, JavaScript, TypeScript, HTML |
| 结构 | 仓库包含 `src/`、`cli/`、`.claude/`、`.claude-plugin/`、`docs/`、`preview/`、`screenshots/`、`skill.json` 和 README |
| 安装面 | README 描述市场/CLI 安装流程和 npm 分发的 CLI 路径 |
| 外部链接 | README 和元数据包含项目主页、徽章资源、包引用和捐赠/相关项目链接 |
| Huayan 适配度 | 对 UI/UX 构思、设计系统评论和实施前审查可能有帮助，但面向 Web/多平台，必须约束在 Qt 6/QML 和工业操作 UI 范围内 |

初始决定：`reference-only`

理由：

- MIT 许可证在学习和参考方面兼容，但本任务不复制第三方内容。
- 仓库包含可执行和可安装的表面，直接采用需要单独的供应链和脚本审计。
- 该技能在 Web/落地页/多平台 UI 指导方面广泛且强大；Huayan 需要克制的工业应用 UI、Qt/QML 可行性、可编辑设计资产和 Runtime/Designer 边界。
- 在 Owner Gate 批准单独的采纳 PR 之前，不应安装、启用、打包或复制。

可能的未来准入路径：

1. 为 `ui-ux-pro-max-skill` 采纳审查打开专用 Atomic Task。
2. 固定上游提交或发布版本。
3. 审计 `src/`、`cli/`、安装命令、包元数据、生成文件和网络行为。
4. 决定构建 Huayan 自有适配技能而非复制上游技能。
5. 针对窄范围的 Huayan UI 任务验证，最好是带有截图或可编辑设计资产的 Qt/QML 设计审查任务。

## 外部技能参考：Anthropic Skills

`https://github.com/anthropics/skills` 是 Agent 技能组织模式的外部参考源。

关键参考事实（未复制第三方内容）：

- 技能组织为自包含文件夹，每个文件夹包含 `SKILL.md` 指令文件和元数据（YAML frontmatter）。
- 仓库包含 `skills/`、`spec/` 和 `template/` 参考目录。
- 许多示例技能带有 Apache-2.0 许可证。
- 文档处理技能（docx、pdf、pptx、xlsx）是源码可用的参考材料，并非完全开源 — 不得视为可自由复制的内容。
- 来自此仓库的所有外部技能保持 `reference-only`，直到通过专用 Atomic Task 进行单独的审查，包含许可证、供应链、安全性和可维护性检查。

## Huayan 技能塑造原则

### 偏好小、任务导向的技能而非广泛通用技能

Huayan 技能必须是窄范围的、单一用途的、可在定义的 Issue 范围内直接执行的。涵盖多个独立关注点的技能应分解为多个较小的技能，每个技能具有清晰的输入、执行流程、输出和禁止使用边界。

### Batch Task 与 Atomic Task 命名规则

- **Atomic Task（原子任务）**：单一目标、单一边界、单一 PR（或明确无 PR）、可独立接受或拒绝。
- **Batch Task（批量任务）**：包含多个明确原子项的有界集合。必须列出每个项、顺序、并行约束、共享不做范围和每项的完成标准。
- 如果任务仅包含一个可执行项，必须命名为 **Atomic Task**，不得称为 Batch Task。
- Batch Task 名称不得作为 worker 扩大 scope 的理由。
- Batch Task 中的每个项仍遵循 Huayan 完成定义：PR merged-main + source branch deleted + result written back。

## 建议首次使用

| 建议状态 | 技能 |
|----------|------|
| 在现有治理内使用 | Planning with Files, Code Review |
| 有条件使用（当任务范围允许时） | Webapp Testing, Code Simplifier, Ralph Loop, PPTX |
| 仅在 Owner Gate 后使用 | MCP Builder, Skill Creator, UI UX Pro Max |
| 仅参考，直到分解或审计 | Superpowers, 外部 `ui-ux-pro-max-skill` |

## Owner Gate 触发条件

当辅助技能将导致以下情况时，Owner Gate 为强制要求：

- 安装或启用外部技能、插件、CLI、包、MCP 服务器或浏览器扩展
- 将第三方技能内容、模板、数据集、截图或代码复制到 Huayan 仓库
- 更改 `.agents/skills/`、worker profile、技能发现路径或 AI Project OS 执行语义
- 引入或修改 MCP 服务器、凭据、webhook、外部网络调用或 GitHub 工作流权限
- 更改产品方向、视觉基线、发布网关、架构或面向公众的材料
- 在仓库工作区外部执行或写入用户主目录作为项目策略的一部分
- 运行可能超出当前 Issue 范围的持久化自动化或迭代循环

## 禁止用途

Worker 不得：

- 将辅助技能视为任务源
- 使用辅助技能绕过 GitHub Issue / PR 流程
- 在普通文档或代码任务期间安装、启用或复制外部技能
- 让广泛技能将 Atomic Task 扩展为 Batch Task
- 使用 UI/UX 辅助技能覆盖 Huayan 产品定义、工业 UI 约束或 Qt/QML 可行性
- 使用 PPT 或报告技能创建 GitHub / docs 中不存在的新项目事实
- 使用 MCP 相关技能创建服务、机密或网络权限而没有 Owner Gate

## PR 证据要求

任何新增或更改辅助技能准入决定的 PR 必须包含：

- 源 Issue 和候选技能列表
- 每个候选者的准入分类
- 如果需要，Owner Gate 决定
- 是否复制了第三方内容
- 任何外部引用的许可证和来源 URL
- 供应链和脚本风险摘要
- 验证命令
- 明确声明未更改业务代码和无关文档

## 当前决定

本文档仅建立评估和准入策略。

本任务未安装、启用、打包、复制或批准直接使用任何外部技能。唯一立即可用的结果是未来 Issue 驱动评估的治理规则。

