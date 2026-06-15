# Huayan Skills Registry

> Status: active
> Language: CN
> Maintainer: Project Owner
> Issue: #681
> Last updated: 2026-06-15

本文是 Huayan Skills 的治理清单。`.agents/README.md` 继续作为 AI Agent 资产目录入口，本文件负责记录 Skill 的状态、风险、来源和使用边界。

---

## 字段说明

| 字段 | 说明 |
|---|---|
| Skill | `.agents/skills/<skill>/SKILL.md` 的目录名 |
| Category | Core / Workflow / Planning / Review / Governance / Debug / Utility / Design / Migration |
| Status | proposal / active / restricted / deprecated / archived / blocked |
| Risk | low / medium / high / owner-gate |
| Source | local / local-adapted / external-reference |
| Auto execution | 是否允许在 Issue 范围内自动执行 |
| Owner Gate | not-required / conditional / required |
| Validation | 最低验证要求 |
| Governance note | 治理备注 |

---

## Registry

| Skill | Category | Status | Risk | Source | Auto execution | Owner Gate | Validation | Governance note |
|---|---|---|---|---|---|---|---|---|
| atomic-task-gate | Planning | active | medium | local | no | conditional | Issue gate comment | 执行前判定，不直接改文件 |
| audit | Governance | restricted | high | local | no | conditional | Review evidence | 审计类 Skill 只能输出证据和风险，不替代裁决 |
| branch-cleanup | Governance | restricted | high | local | no | conditional | Branch lifecycle evidence | 只处理已合并 PR 源分支 |
| branch-lifecycle | Workflow | restricted | high | local | no | conditional | Branch status evidence | 不允许直接推 main |
| code-review | Review | active | medium | local | no | conditional | Review evidence | 只能复核 PR 范围 |
| coding | Core | restricted | high | local | yes-scoped | conditional | Build/test or task validation | 仅限已通过 Atomic Task Gate 的 Issue |
| context-pruning | Utility | active | low | local | no | not-required | Summary check | 只能优化上下文，不得改变事实源 |
| debug-radar | Debug | active | medium | local | yes-scoped | conditional | Repro / logs / fix evidence | 调试必须绑定 Issue 或 PR |
| docs-migration | Migration | active | medium | local | yes-scoped | conditional | Link / encoding checks | 仅限窄范围文档迁移 |
| docs-whisperer | Review | active | low | local | no | not-required | Documentation review evidence | 文档审阅，不替代 PO 裁决 |
| git-commit | Core | restricted | medium | local | no | conditional | Commit diff review | 生成提交说明，不得绕过 PR |
| issue-gardener | Workflow | restricted | medium | local | no | conditional | Issue state evidence | 标签和状态变更需可追溯 |
| issue-splitter | Planning | active | low | local | no | not-required | Split proposal | 拆分建议，不直接执行子任务 |
| issue-triage | Planning | active | low | local | no | not-required | Intake comment | 接手前分流 |
| light-omo-workflow | Workflow | restricted | high | local | yes-scoped | required | Runbook checklist | 组织 OpenSpec + OpenCode + OMO 轻量链路，不启用高自治 |
| local-validation | Core | active | medium | local | yes-scoped | conditional | Validation log | 只运行任务范围内验证 |
| omo-review | Review | restricted | high | local | no | required | Review evidence | OMO 只做受控复核，不合并、不关闭 |
| opencode-execution | Core | restricted | high | local | yes-scoped | required | Diff + validation evidence | OpenCode 执行必须受 Issue / Owner Gate 约束 |
| owner-gate | Governance | active | owner-gate | local | no | required | Owner Gate record | 只能记录和执行裁决，不得自批 |
| planning | Planning | active | low | local | no | not-required | Plan comment | 计划必须回写 Issue / PR |
| pr | Workflow | restricted | high | local | no | conditional | PR body + validation | 不允许自动合并 |
| pr-narrator | Workflow | active | low | local | no | not-required | PR body check | 只生成描述，不改变代码 |
| qt-cmake-qml-debug | Debug | active | medium | local | yes-scoped | conditional | Build/log evidence | 限 Qt/CMake/QML 调试范围 |
| release-executor | Workflow | restricted | owner-gate | local | no | required | Release checklist | 发布类任务必须 Owner Gate |
| repo-cartographer | Utility | active | low | local | no | not-required | Map output | 只做结构梳理 |
| retrospective-bot | Workflow | active | low | local | no | not-required | Retrospective notes | 只做复盘总结 |
| screen-recording | Utility | restricted | medium | local | no | conditional | Asset provenance | 涉及素材和隐私需审查 |
| screenshot-capture | Utility | restricted | medium | local | no | conditional | Asset provenance | 涉及素材和隐私需审查 |
| spec-aligner | Review | active | medium | local | no | conditional | Spec alignment evidence | 对齐规格，不改规格事实源 |
| ui-ux-pro-max | Design | restricted | medium | local | yes-scoped | conditional | Design artifact + review | UI/UX 输出需绑定 Issue 和素材授权 |
| validation | Core | active | medium | local | yes-scoped | conditional | Validation log | 验证失败必须分类并回写 |

---

## 当前治理结论

1. 31 个 Skill 暂不删除，先全部纳入 Registry。
2. `restricted` Skill 可用但必须绑定明确 Issue / PR 范围。
3. `owner-gate` 风险项必须有 Owner Gate 记录后才能执行。
4. 外部 Skill Pack 默认不进入 Registry 的 active 集合；只能作为 external-reference 另行审查。
5. 后续 PR 应把 `check_agent_assets.py` 扩展为 Registry 与 `.agents/README.md`、实际目录的一致性检查。

---

## 下一步审查任务

- 逐个打开 `.agents/skills/*/SKILL.md`，复核章节完整性。
- 标记缺少 Validation / Forbidden / Blocked conditions 的 Skill。
- 审查 `.agents/external/` 中的外部引用，不允许默认启用。
- 将脚本检查从文件存在性升级为结构一致性检查。
