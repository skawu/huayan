# Huayan Skills Registry

> Status: active
> Language: CN
> Maintainer: Project Owner
> Owner Issue: #681
> Applies to: `.agents/skills/*/SKILL.md`
> Last updated: 2026-06-16

本文是 Huayan / OpenHuayan AI Project OS 的 **Skills 当前状态事实源**。

它负责登记项目当前允许识别和引用的 Skill，并给出每个 Skill 的状态、风险、执行权限、Owner Gate、3O 关系、证据要求和当前整改备注。

本文不承担以下职责：

- 不替代 `skill-governance-standard.md` 中的治理制度。
- 不替代具体 `.agents/skills/<skill>/SKILL.md` 的使用说明。
- 不替代逐项审查报告。
- 不替代外部 Skill / Skill Pack 专项审查。
- 不替代 GitHub Issue / PR 事实源。

---

## 1. 文档定位

| 文档 | 定位 |
|---|---|
| `.agents/README.md` | AI Agent 资产入口与快速索引。 |
| `skill-governance-standard.md` | Skill 生命周期、准入、禁用、外部引用、变更流程和验证要求。 |
| `skills-registry.md` | Skill 当前状态、风险、权限和整改状态事实源。 |
| `skills-content-review-2026-06-16.md` | 本轮 31 个 Skill 内容逐项审查报告。 |
| `external-skill-review-2026-06-16.md` | 外部 Skill / Skill Pack 引用审查。 |
| `tool-adapter-policy.md` | OpenSpec、OpenCode、Oh-My-OpenAgent 等工具适配策略。 |

---

## 2. Registry 使用原则

1. `.agents/README.md` 提供入口，本文件提供状态事实。
2. Registry 只能描述当前状态，不直接授权越过 GitHub Issue / PR、Owner Gate 或验证要求。
3. `active` 表示可在边界内使用，不表示可自由执行。
4. `restricted` 表示必须绑定明确 Issue / PR 范围。
5. `owner-gate` 或 `required` 表示必须先有 Owner Gate 记录。
6. 3O 工具体系必须服从 `atomic-task-gate`、GitHub Issue / PR 和 Owner Gate。
7. 外部 Skill Pack 默认不进入 active 集合，只能作为 external-reference 另行审查。

---

## 3. 字段定义

| 字段 | 说明 |
|---|---|
| Skill | `.agents/skills/<skill>/SKILL.md` 的目录名。 |
| OS Node | 对应 AI Project OS 抽象节点。 |
| Category | Core / Workflow / Planning / Review / Governance / Debug / Utility / Design / Migration。 |
| Status | proposal / active / restricted / deprecated / archived / blocked。 |
| Risk | low / medium / high / owner-gate。 |
| Source | local / local-adapted / external-reference。 |
| 3O relation | 与 OpenSpec / OpenCode / Oh-My-OpenAgent 的关系。 |
| Auto execution | no / yes-scoped / manual-only / blocked。 |
| Owner Gate | not-required / conditional / required。 |
| Evidence | 最低证据要求。 |
| Boundary | 最关键的执行边界。 |
| Review note | 当前治理备注或整改方向。 |

状态、风险、准入和变更流程的制度性定义见 `skill-governance-standard.md`。

---

## 4. Skills Registry

| Skill | OS Node | Category | Status | Risk | Source | 3O relation | Auto execution | Owner Gate | Evidence | Boundary | Review note |
|---|---|---|---|---|---|---|---|---|---|---|---|
| atomic-task-gate | Gate | Planning | active | medium | local | 3O 前置门禁 | no | conditional | Issue gate comment | 不直接改文件，不替代 Owner Gate | 内容合理，是 3O 开工前置判断。 |
| audit | Review / Record | Governance | restricted | high | local | 3O 后置审计 | no | conditional | Audit report / review evidence | 只输出证据和风险，不替代裁决 | 与 code-review 拆清：定位为治理审计。 |
| branch-cleanup | Change / Record | Governance | restricted | high | local | PR 后置清理 | yes-scoped | conditional | Branch deletion evidence | 只处理已合并 PR 源分支 | 边界清晰，可保留。 |
| branch-lifecycle | Change | Workflow | restricted | high | local | 支撑 OpenCode 分支流程 | yes-scoped | conditional | Branch status evidence | 不直接推 main，不使用无授权 force push | 需补充分支冲突和非快进停止条件。 |
| code-review | Review | Review | active | medium | local | OMO / 人工 review 适配 | no | conditional | Review comment | 只复核 PR 范围，不合并 | 与 audit 拆清：定位为 PR 合并前复核。 |
| coding | Execution | Core | restricted | high | local | OpenCode 执行约束 | yes-scoped | conditional | Build / test / task validation | 仅限已通过 Atomic Task Gate 的 Issue | 内容基本合理。 |
| context-pruning | Plan / Record | Utility | active | low | local | 3O 上下文治理 | no | not-required | Summary check | 不能改变事实源 | 可保留，后续可压缩正文。 |
| debug-radar | Execution / Validation | Debug | active | medium | local | OpenCode 调试辅助 | yes-scoped | conditional | Repro / logs / fix evidence | 不删除错误处理来掩盖失败 | 需补齐 GitHub write-back、Forbidden、Stop conditions。 |
| docs-migration | Change / Record | Migration | active | medium | local | 文档执行辅助 | yes-scoped | conditional | Link / encoding checks | 仅限窄范围迁移 | 边界清晰。 |
| docs-whisperer | Review | Review | active | low | local | 文档 review 辅助 | no | not-required | Documentation review evidence | 不改变文档含义 | 需补齐 Validation 和 Stop conditions。 |
| git-commit | Change | Core | restricted | medium | local | OpenCode 提交辅助 | no | conditional | Commit diff review | 不绕过 PR | 建议定位为提交建议；实际提交需在授权分支内。 |
| issue-gardener | Work Item | Workflow | restricted | medium | local | Issue 元数据治理 | no | conditional | Issue state evidence | 默认只建议，授权后才修改元数据 | P1：需降权整改。 |
| issue-splitter | Work Item / Plan | Planning | active | low | local | OpenSpec / OMO 拆分前置 | no | not-required | Split proposal | 不直接执行子任务 | 与 atomic-task-gate、planning 互补。 |
| issue-triage | Work Item | Planning | active | low | local | 接手前分流 | no | not-required | Intake comment | 不从聊天补全验收标准 | 内容合理。 |
| light-omo-workflow | Plan / Execution / Review | Workflow | restricted | high | local | 3O 主流程组织 | yes-scoped | required | Runbook checklist | 不启用高自治，不自动合并 | 正确把 Atomic Task Gate 放在 3O 之前。 |
| local-validation | Validation | Core | active | medium | local | PR 前本地验证 | yes-scoped | conditional | Validation log | 不用 CI 替代本地验证 | 与 validation 拆清：本地执行版。 |
| omo-review | Review | Review | restricted | high | local | OMO 受控 review | no | required | Review evidence | 不合并、不关闭、不替代 Owner Gate | 内容合理。 |
| opencode-execution | Execution | Core | restricted | high | local | OpenCode 执行约束 | yes-scoped | required | Diff + validation evidence | 不直接推 main，不启用外部链路 | 3O Execution 核心 Skill。 |
| owner-gate | Gate | Governance | active | owner-gate | local | 3O 上位人工门禁 | manual-only | required | Owner Gate record | 只能记录和执行裁决，不得自批 | 必须保留。 |
| planning | Plan | Planning | active | low | local | OpenSpec / OMO 规划前置 | no | not-required | Plan comment | 正式证据必须回写 GitHub | P1：修正 `.omo/evidence/` 作为正式证据的表述。 |
| pr | Change / Record | Workflow | restricted | high | local | OpenCode 交付出口 | no | conditional | PR body + validation | 不自行合并 | 内容合理。 |
| pr-narrator | Record | Workflow | active | low | local | PR 记录增强 | no | not-required | PR body check | 只生成或更新 PR body，不改变状态 | 与 pr 拆清边界。 |
| qt-cmake-qml-debug | Execution / Validation | Debug | active | medium | local | Qt 专项调试 | yes-scoped | conditional | Build / log evidence | 不绕过 QML / CMake 验证 | 需补齐 Forbidden 和 Stop conditions。 |
| release-executor | Release / Gate | Workflow | restricted | owner-gate | local | 发布人工门禁流程 | manual-only | required | Release checklist | 不自动 tag，不自动 release，不跳过人工验收 | P1：强化发布禁止项。 |
| repo-cartographer | Record | Utility | active | low | local | 仓库理解辅助 | no | not-required | Map output | 不作为架构事实源直接覆盖规范 | 应明确只输出结构地图。 |
| retrospective-bot | Record / Improve | Workflow | active | low | local | 复盘辅助 | no | not-required | Retrospective notes | 治理修改必须另开 PR | 需补齐 Forbidden 和 Stop conditions。 |
| screen-recording | Validation / Record | Utility | restricted | medium | local | 发布 / UI 证据辅助 | no | conditional | Asset provenance | 不提交含隐私、路径、终端、客户数据的素材 | 需补齐隐私和提交路径规则。 |
| screenshot-capture | Validation / Record | Utility | restricted | medium | local | 发布 / UI 证据辅助 | no | conditional | Asset provenance | 不提交含隐私、路径、终端、客户数据的素材 | 需补齐隐私和提交路径规则。 |
| spec-aligner | Spec / Review | Review | active | medium | local | OpenSpec / Markdown Spec 对齐 | no | conditional | Spec alignment evidence | 不直接改 canonical 规范事实源 | 需强调只输出对齐建议，不直接改事实源。 |
| ui-ux-pro-max | Design / Review | Design | restricted | medium | local-adapted | UI/UX 设计辅助 | yes-scoped | conditional | Design artifact + review | 必须绑定 Issue、素材授权和 Huayan 技术栈 | P1：本地化为 Qt/QML 工业 UI Skill。 |
| validation | Validation | Core | active | medium | local | 通用验证规则 | yes-scoped | conditional | Validation log | 不伪造、不跳过、不混淆失败分类 | 与 local-validation 拆清：规则层。 |

---

## 5. 当前治理判断

| 判断项 | 结论 |
|---|---|
| 是否建议删除 Skill | 暂不删除。 |
| 是否全部可自由使用 | 否。必须按 Status、Risk、Auto execution 和 Owner Gate 控制。 |
| 是否与 3O 冲突 | 总体不冲突；3O 必须服从 Atomic Task Gate 和 Owner Gate。 |
| 当前最大问题 | 部分 Skill 边界不够企业级，尤其是 `ui-ux-pro-max`、`issue-gardener`、`planning`、`release-executor`、`branch-lifecycle`。 |
| 当前执行策略 | 保留 Registry，按整改队列逐项修正。 |

---

## 6. 整改队列摘要

### P1

| Skill | 整改目标 | 接收标准 |
|---|---|---|
| ui-ux-pro-max | 本地化裁剪为 Huayan Qt/QML 工业 UI Skill | 移除 Web/Mobile 多栈默认口径，聚焦 Qt/QML、SCADA/HMI、工业设计、Designer/Runtime。 |
| issue-gardener | 降低 Issue 元数据修改权限 | 默认只输出建议；只有明确授权或 Owner Gate 后才修改 label/milestone/assignee。 |
| planning | 修正 `.omo/` 证据源表述 | `.omo/` 仅为过程输出；正式证据回写 GitHub Issue / PR。 |
| release-executor | 强化发布禁止项 | 明确不得自动 tag、自动 release、跳过人工验收或 Owner Gate。 |
| branch-lifecycle | 强化分支高风险边界 | rebase 冲突、push 风险、非快进、复杂冲突必须停止并回写。 |

### P2

| Skill | 整改目标 |
|---|---|
| audit / code-review | 拆清职责：PR 前 review vs 合并后治理审计。 |
| validation / local-validation | 拆清职责：规则层 vs 本地执行层。 |
| pr / pr-narrator | 拆清职责：PR 生命周期 vs PR 正文生成。 |
| screen-recording / screenshot-capture | 补齐素材隐私、路径、提交前审查和禁止项。 |
| debug-radar / qt-cmake-qml-debug | 补齐 Forbidden、Stop conditions、GitHub 回写。 |
| repo-cartographer / retrospective-bot | 补齐不替代事实源、治理修改另开 PR 的禁止项。 |

详细逐项分析见 `skills-content-review-2026-06-16.md`。

---

## 7. 更新规则

1. 新增、删除、改名 Skill 时，必须同步更新本 Registry 和 `.agents/README.md`。
2. 修改 Status、Risk、Auto execution 或 Owner Gate 时，必须在 PR 中说明原因和影响。
3. 引入外部 Skill Pack 时，必须先完成外部引用审查，不得直接进入 active。
4. 本 Registry 与实际 `.agents/skills/` 目录不一致时，必须优先修复 Registry 漂移。
5. 本 Registry 的状态字段应逐步纳入 `check_agent_assets.py` 检查。
