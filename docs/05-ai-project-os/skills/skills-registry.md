# Huayan Skills Registry

> Status: active
> Language: CN
> Maintainer: Project Owner
> Owner Issue: #681
> Applies to: `.agents/skills/*/SKILL.md`
> Last updated: 2026-06-17

本文是 Huayan / OpenHuayan AI Project OS 的 **Skills 目标基线**。

它定义项目允许存在的 Skill、目标职责、风险等级、执行权限、Owner Gate 要求、3O 适配位置和不可突破边界。

本文不记录治理过程，不记录临时偏差，不作为逐项整改日志。实际 Skill 内容与本目标基线不一致时，应在 GitHub Issue / PR 中记录偏差，并通过独立 PR 修正 Skill 或修正本基线。

---

## 1. 文档定位

| 文档 | 定位 |
|---|---|
| `.agents/README.md` | AI Agent 资产入口与快速索引。 |
| `skill-governance-standard.md` | Skill 生命周期、准入、禁用、外部引用、变更流程和验证要求。 |
| `skills-registry.md` | Skills 目标基线：定义允许的 Skill、目标职责、权限边界和控制要求。 |
| `tool-adapter-policy.md` | OpenSpec、OpenCode、Oh-My-OpenAgent 等工具适配策略。 |

---

## 2. 基线原则

1. Registry 定义目标状态，不写过程流水账。
2. 具体 Skill 可以落后于目标基线，但偏差必须记录到 GitHub Issue / PR，不混入 Registry 正文。
3. `active` 表示目标上可在边界内使用，不表示可自由执行。
4. `restricted` 表示目标上必须绑定明确 Issue / PR 范围。
5. `manual-only` 表示目标上只能人工执行，Agent 只能提供检查清单或记录。
6. Owner Gate 为 `required` 的 Skill，不得由 Agent 自批。
7. 3O 工具体系必须服从 `atomic-task-gate`、GitHub Issue / PR、Owner Gate 和验证证据。
8. 外部 Skill Pack 默认不进入目标基线；完成专项审查和 Owner Gate 后，才可登记为 `local-adapted` 或 `external-reference`。
9. Registry 中存在的 Skill 不等于默认执行链。默认执行链只包含最小可用 Skill Pack，其余 Skill 必须按需触发或继续验证价值。

---

## 3. 字段定义

| 字段 | 说明 |
|---|---|
| Skill | `.agents/skills/<skill>/SKILL.md` 的目录名。 |
| Target role | 该 Skill 在 Huayan 中的目标职责。 |
| 3O position | 与 OpenSpec、OpenCode、Oh-My-OpenAgent 的目标关系。 |
| Target status | 目标状态：proposal / active / restricted / deprecated / archived / blocked。 |
| Risk class | 风险等级：low / medium / high / owner-gate。 |
| Execution mode | 执行模式：no / yes-scoped / manual-only / blocked。 |
| Owner Gate | not-required / conditional / required。 |
| Required evidence | 最低证据要求。 |
| Non-negotiable boundary | 不可突破边界。 |

生命周期、准入、禁用和变更流程的制度性定义见 `skill-governance-standard.md`。

---

## 4. Target Skills Catalog

| Skill | Target role | 3O position | Target status | Risk class | Execution mode | Owner Gate | Required evidence | Non-negotiable boundary |
|---|---|---|---|---|---|---|---|---|
| atomic-task-gate | 判断 Issue 是否达到可执行粒度 | 3O 前置门禁 | active | medium | no | conditional | Issue gate comment | 不改文件；不替代 Owner Gate；Parent / Epic 不直接执行。 |
| audit | 对交付结果、流程和治理风险做审计 | 3O 后置审计 | restricted | high | no | conditional | Audit report / review evidence | 只输出证据和风险，不替代裁决、不合并、不关闭。 |
| branch-cleanup | 维护已完成 PR 的源分支 | PR 后置清理 | restricted | high | yes-scoped | conditional | Branch action evidence | 只处理已合并 PR 的源分支；不处理 main、release、长期维护分支。 |
| branch-lifecycle | 管理任务分支生命周期 | 支撑 OpenCode 分支流程 | restricted | high | yes-scoped | conditional | Branch status evidence | 不直接推 main；非快进、冲突、强制更新风险必须停止并回写。 |
| code-review | 对 PR 范围内代码和文档进行合并前复核 | OMO / 人工 review 适配 | active | medium | no | conditional | Review comment | 只复核 PR 范围；不合并、不关闭、不替代 audit。 |
| coding | 在已授权 Issue 范围内完成代码或文档修改 | OpenCode 执行约束 | restricted | high | yes-scoped | conditional | Diff + build/test/task validation | 必须通过 Atomic Task Gate；不得扩大范围；不得绕过 PR。 |
| context-pruning | 管理长上下文的裁剪和摘要 | 3O 上下文治理 | active | low | no | not-required | Summary check | 只能压缩上下文，不得改变事实源或新增事实。 |
| debug-radar | 分析和定位运行时、构建、测试问题 | OpenCode 调试辅助 | active | medium | yes-scoped | conditional | Repro / logs / fix evidence | 不得跳过测试或掩盖失败。 |
| docs-migration | 执行窄范围文档迁移 | 文档执行辅助 | active | medium | yes-scoped | conditional | Link / encoding checks | 只迁移明确范围；不得改写规范事实源。 |
| docs-whisperer | 对文档表达、结构和清晰度做审阅 | 文档 review 辅助 | active | low | no | not-required | Documentation review evidence | 不改变文档事实含义；不替代 PO 裁决。 |
| git-commit | 生成提交说明和提交前检查建议 | OpenCode 提交辅助 | restricted | medium | no | conditional | Commit diff review | 不绕过 PR；实际提交必须在授权分支内。 |
| issue-gardener | 维护 Issue 元数据建议和状态一致性 | Issue 元数据治理 | restricted | medium | no | conditional | Issue state evidence | 默认只提出建议；修改 label/milestone/assignee 必须有明确授权。 |
| issue-splitter | 将过大需求拆成可执行子任务 | OpenSpec / OMO 拆分前置 | active | low | no | not-required | Split proposal | 不直接执行子任务；不把拆分建议当作已批准范围。 |
| issue-triage | 接手前分流和初判 Issue | 接手前分流 | active | low | no | not-required | Intake comment | 不从聊天补全缺失验收标准；不替代 Atomic Task Gate。 |
| light-omo-workflow | 组织轻量 3O 工作流 | 3O 主流程组织 | restricted | high | yes-scoped | required | Runbook checklist | 不启用高自治；不自动合并；不自动关闭 Issue。 |
| local-validation | 在本地执行任务范围内验证 | PR 前本地验证 | active | medium | yes-scoped | conditional | Validation log | 不用 CI 替代本地验证；不能伪造 PASS。 |
| omo-review | 使用 OMO 角色进行受控复核 | OMO 受控 review | restricted | high | no | required | Review evidence | 不合并、不关闭、不替代 Owner Gate。 |
| opencode-execution | 使用 OpenCode 执行已授权任务 | OpenCode 执行约束 | restricted | high | yes-scoped | required | Diff + validation evidence | 不直接推 main；不启用外部链路；不扩大 Issue 范围。 |
| owner-gate | 记录和执行 Owner 裁决 | 3O 上位人工门禁 | active | owner-gate | manual-only | required | Owner Gate record | Agent 不得自批；不得伪造授权。 |
| planning | 制定任务计划和执行拆分 | OpenSpec / OMO 规划前置 | active | low | no | not-required | Plan comment | 正式证据必须回写 GitHub；`.omo/` 只能是过程输出。 |
| pr | 管理 PR 生命周期和交付出口 | OpenCode 交付出口 | restricted | high | no | conditional | PR body + validation | 不自行合并；不绕过 review；不关闭 Issue 伪装完成。 |
| pr-narrator | 生成或更新 PR 描述 | PR 记录增强 | active | low | no | not-required | PR body check | 只处理 PR body 文案；不创建 PR、不改状态、不改代码。 |
| qt-cmake-qml-debug | 专项处理 Qt / CMake / QML 调试 | Qt 专项调试 | active | medium | yes-scoped | conditional | Build / log evidence | 不绕过 QML / CMake 验证；不删除失败用例。 |
| release-executor | 执行发布检查清单 | 发布人工门禁流程 | restricted | owner-gate | manual-only | required | Release checklist | 不自动 tag、不自动 release、不跳过人工验收。 |
| repo-cartographer | 梳理仓库结构和模块地图 | 仓库理解辅助 | active | low | no | not-required | Map output | 不直接覆盖架构事实源；正式结构变更必须走 PR。 |
| retrospective-bot | 生成任务复盘和改进建议 | 复盘辅助 | active | low | no | not-required | Retrospective notes | 只输出复盘建议；治理修改必须另开 PR。 |
| screen-recording | 生成录屏类证据或说明素材 | 发布 / UI 证据辅助 | restricted | medium | no | conditional | Asset provenance | 不提交含隐私、路径、终端、敏感信息的素材。 |
| screenshot-capture | 生成截图类证据或说明素材 | 发布 / UI 证据辅助 | restricted | medium | no | conditional | Asset provenance | 不提交含隐私、路径、终端、敏感信息的素材。 |
| spec-aligner | 对齐规格、实现和 Issue 范围 | OpenSpec / Markdown Spec 对齐 | active | medium | no | conditional | Spec alignment evidence | 只输出对齐建议；不直接改 canonical 规范事实源。 |
| ui-ux-pro-max | 生成 Huayan Qt/QML 工业 UI/UX 设计输出 | UI/UX 设计辅助 | restricted | medium | yes-scoped | conditional | Design artifact + review | 必须绑定 Issue、素材授权和 Huayan 技术栈；不得按通用 Web/Mobile Skill 默认执行。 |
| validation | 定义通用验证规则和失败分类 | 通用验证规则 | active | medium | yes-scoped | conditional | Validation log | 不伪造、不跳过、不混淆失败分类。 |

---

## 5. 使用分层与默认启用策略

本 Registry 保留 31 个目标 Skill，但默认执行链只启用最小可用 Skill Pack。未进入默认包的 Skill 不代表无效，而是必须按需触发、继续验证价值，或进入合并 / 降级 / 归档候选。

### 5.1 默认最小 Skill Pack

默认最小包用于日常 AI 开发闭环，优先保证任务边界、分支安全、PR 交付、验证证据和 Qt 工程调试能力。

| Tier | Skill | 说明 |
|---|---|---|
| Core | atomic-task-gate | 判断是否可执行。 |
| Core | owner-gate | 人工裁决上位门禁。 |
| Core | planning | 计划和拆分，但不替代授权。 |
| Core | coding | 代码实现边界。 |
| Core | git-commit | 提交前检查和 main 写入红线。 |
| Core | branch-lifecycle | 分支生命周期和风险停止条件。 |
| Core | pr | PR 交付出口。 |
| Core | validation | 通用验证规则和失败分类。 |
| Core | local-validation | 本地验证证据。 |
| Core | opencode-execution | OpenCode / Coding Agent 执行边界。 |
| Engineering | qt-cmake-qml-debug | Huayan Qt / QML / CMake 高频专项。 |
| Review | code-review | PR 范围复核。 |
| Context | context-pruning | 长上下文裁剪，不改变事实。 |

### 5.2 按需启用 Skill

以下 Skill 不进入默认执行链。只有当 Issue / PR 明确需要对应能力时才启用。

| Skill | 触发条件 |
|---|---|
| audit | 需要后置审计或治理风险报告。 |
| branch-cleanup | 需要处理已合并 PR 的源分支清理。 |
| debug-radar | 非 Qt 专项的构建、运行、测试问题定位。 |
| docs-migration | 明确范围的文档迁移。 |
| issue-gardener | Issue 元数据建议或授权修改。 |
| issue-splitter | 大 Issue 需要拆分。 |
| light-omo-workflow | 明确需要轻量 3O 流程组织。 |
| local-validation | 已在默认包，按任务要求实际执行。 |
| omo-review | 需要受控 OMO 复核。 |
| release-executor | 发布检查和人工门禁。 |
| repo-cartographer | 新 Agent 接手或架构地图梳理。 |
| spec-aligner | 需要规格、Issue、实现对齐。 |
| ui-ux-pro-max | Huayan Qt/QML 工业 UI/UX 设计任务。 |

### 5.3 合并、降级或归档候选

以下 Skill 应先进入必要性复核，不应在缺少具体场景时默认触发。

| Skill | 候选处理 | 原因 |
|---|---|---|
| docs-whisperer | 合并 / 降级候选 | 与 docs-migration、pr-narrator 存在表达类重叠。 |
| pr-narrator | 合并候选 | 只处理 PR body 文案，可能并入 pr。 |
| retrospective-bot | 降级候选 | 没有固定复盘流程前，作为 reference 更合适。 |
| screen-recording | 合并候选 | 可与 screenshot-capture 合并为 evidence-capture。 |
| screenshot-capture | 合并候选 | 可与 screen-recording 合并为 evidence-capture。 |
| issue-triage | 合并候选 | 与 issue-gardener / issue-splitter 边界重叠。 |

---

## 6. 偏差处理

1. 若实际 `SKILL.md` 与本基线不一致，在 GitHub Issue / PR 中记录偏差。
2. 若目标基线本身需要调整，必须通过 PR 修改本文件，并说明原因、影响和回滚方式。
3. 若 Skill 存在安全、许可证、越权或事实源风险，应按 `skill-governance-standard.md` 降级为 deprecated、archived 或 blocked。
4. Registry 不记录临时执行过程，不记录单次任务结果，不记录已完成/未完成流水账。
5. 若默认最小 Skill Pack 与实际执行经验不匹配，应通过 PR 调整本 Registry 的使用分层。

---

## 7. 更新规则

1. 新增、删除、改名 Skill 时，必须同步更新本 Registry 和 `.agents/README.md`。
2. 修改 Target status、Risk class、Execution mode、Owner Gate 或使用分层时，必须在 PR 中说明原因和影响。
3. 引入外部 Skill Pack 时，必须先完成外部引用审查，不得直接进入 active。
4. 本 Registry 与实际 `.agents/skills/` 目录不一致时，必须优先处理 Registry 漂移。
5. 本 Registry 的基线字段应逐步纳入 `check_agent_assets.py` 检查。
