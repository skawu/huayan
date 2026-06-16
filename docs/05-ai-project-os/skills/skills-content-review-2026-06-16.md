# Huayan Skills 内容逐项审查报告（2026-06-16）

> Status: draft
> Issue: #681
> Scope: `.agents/skills/*/SKILL.md`

本报告按当前 Huayan 工具体系（GitHub Issue / PR + OpenSpec + OpenCode + Oh-My-OpenAgent）逐项审查 31 个 Skill，重点判断：

1. 是否与 3O 工具体系冲突。
2. 内容是否完整。
3. 是否存在权限过度或职责重叠。
4. 后续是否需要整改。

## 总体结论

- 31 个 Skill 均可继续纳入治理，不建议直接删除。
- `atomic-task-gate` 与 3O 不冲突，是 3O 前置门禁。
- 主要问题不是“不可用”，而是部分 Skill 需要收窄授权、补齐 Validation / Forbidden / Stop conditions。
- `ui-ux-pro-max` 与 Huayan Qt/QML 工业 UI 主线不完全匹配，必须本地化裁剪。
- `audit` 与 `code-review`、`validation` 与 `local-validation`、`pr` 与 `pr-narrator` 有职责重叠，需要在文档中进一步拆清边界。

## 逐项审查表

| Skill | 与 3O 关系 | 完整性 | 是否过度 | 审查结论 |
|---|---|---|---|---|
| atomic-task-gate | 3O 前置门禁 | 基本完整 | 不过度 | 保留。它决定 Issue 是否可进入 OpenSpec / OpenCode / OMO 流程。 |
| audit | 3O 后置审计 | 完整但偏重 | 有轻微重叠 | 保留为合并后或治理审计；与 code-review 拆清边界。 |
| branch-cleanup | 3O 后置清理 | 完整 | 不过度 | 保留。范围很窄，仅清理已合并 PR 源分支。 |
| branch-lifecycle | 支撑 OpenCode 分支流程 | 基本完整 | 有轻微过度 | 保留但建议增加复杂冲突、force push、rebase 失败时的停止条件。 |
| code-review | OMO / 人工 review 适配 | 完整但偏大 | 与 audit 重叠 | 保留为 PR 合并前复核；安全和 CI 检查可保留，但需避免替代 audit。 |
| coding | OpenCode 执行约束 | 基本完整 | 不过度 | 保留。已要求 Atomic Task、PR、验证和依赖边界。 |
| context-pruning | 3O 上下文治理 | 完整但过长 | 不过度 | 保留。建议压缩正文，保留规则表和禁止项。 |
| debug-radar | OpenCode 调试辅助 | 缺少 GitHub write-back / Forbidden | 不过度 | 需要补齐 Forbidden、Blocked conditions 和回写要求。 |
| docs-migration | 文档执行辅助 | 完整 | 不过度 | 保留。边界清晰，适合窄范围文档迁移。 |
| docs-whisperer | 文档 review 辅助 | 缺少 Validation / Blocked conditions | 不过度 | 需要补齐验证命令和停止条件。 |
| git-commit | 提交规范辅助 | 缺少 Forbidden / Blocked conditions | 有轻微过度 | 建议明确默认只生成提交建议，实际提交需在已授权分支内。 |
| issue-gardener | Issue 元数据治理 | 缺少 Owner Gate 条件 | 存在过度 | 当前写了直接改 label/milestone，应改为默认建议，授权后才修改元数据。 |
| issue-splitter | OpenSpec/OMO 拆分前置 | 基本完整 | 不过度 | 保留。与 atomic-task-gate、planning 互补。 |
| issue-triage | 接手前分流 | 完整 | 不过度 | 保留。默认输出建议和阻断原因。 |
| light-omo-workflow | 3O 主流程组织 | 完整 | 不过度 | 保留。正确把 Atomic Task Gate 放在 3O 之前。 |
| local-validation | PR 前验证 | 完整 | 与 validation 重叠 | 保留，但建议定义为“本地执行版”；validation 作为通用规则。 |
| omo-review | OMO 受控 review | 完整 | 不过度 | 保留。已明确不合并、不关闭、不替代 Owner Gate。 |
| opencode-execution | OpenCode 执行约束 | 完整 | 不过度 | 保留。是 3O 中 Execution 节点的核心 Skill。 |
| owner-gate | 人工裁决记录 | 完整 | 不过度 | 保留。必须强调不能自批。 |
| planning | 计划与拆分 | 基本完整 | 有一处冲突 | `.omo/evidence/` 不能作为正式证据源，应改为过程输出，正式证据回写 GitHub。 |
| pr | PR 生命周期管理 | 完整 | 不过度 | 保留。已明确不自行合并。 |
| pr-narrator | PR 描述生成 | 基本完整 | 与 pr 重叠 | 保留但应明确只生成/更新 PR body，不创建 PR、不改变状态。 |
| qt-cmake-qml-debug | Qt 专项调试 | 缺少 Forbidden / Blocked conditions | 不过度 | 保留。建议补齐 Qt/QML 调试禁止项和验证失败分类。 |
| release-executor | 发布流程 | 缺少禁止项 | 高风险 | 保留 restricted / owner-gate。补充不得自动 tag、不得自动发布、不得跳过人工验收。 |
| repo-cartographer | 仓库结构梳理 | 缺少 Forbidden / Blocked conditions | 有轻微过度 | 保留但应明确默认只输出地图，不直接维护架构事实源。 |
| retrospective-bot | 复盘 | 缺少 Forbidden / Blocked conditions | 不过度 | 保留。建议明确只输出复盘建议，治理修改另开 PR。 |
| screen-recording | 录屏证据 | 缺少 Forbidden / Blocked conditions | 有素材风险 | 保留 restricted。补充隐私、路径、提交前审查和不提交临时文件。 |
| screenshot-capture | 截图证据 | 缺少 Forbidden / Blocked conditions | 有素材风险 | 保留 restricted。补充隐私、路径、提交前审查和不提交临时文件。 |
| spec-aligner | 规格对齐 | 完整但偏强 | 有轻微过度 | 保留。建议明确只输出范围文档和差异分析，不直接改规格事实源。 |
| ui-ux-pro-max | UI/UX 设计辅助 | 内容很全但不本地化 | 明显过宽 | 必须本地化裁剪为 Huayan Qt/QML 工业 UI Skill，移除 Web/Mobile 多栈默认适配。 |
| validation | 通用验证 | 完整 | 与 local-validation 重叠 | 保留但定位为验证规范；local-validation 负责本地执行流程。 |

## P1 整改建议

1. `ui-ux-pro-max`：本地化改写为 Huayan Qt/QML / 工业 UI / SCADA 设计 Skill。
2. `issue-gardener`：从“直接修改 Issue 元数据”改为“默认建议，授权后执行”。
3. `planning`：删除或降级 `.omo/evidence/` 作为正式证据路径的表述。
4. `release-executor`：补充禁止自动 tag、自动 release、跳过 Owner Gate。
5. `branch-lifecycle`：补充复杂冲突、force push、rebase 失败时必须停止。

## P2 整改建议

1. `audit` / `code-review`：拆清职责边界。
2. `validation` / `local-validation`：拆清规则与执行边界。
3. `pr` / `pr-narrator`：拆清生命周期管理与正文生成边界。
4. `screen-recording` / `screenshot-capture`：补齐素材审查和隐私禁止项。
5. `qt-cmake-qml-debug` / `debug-radar`：补齐停止条件和回写要求。

## 与 3O 的统一口径

所有 Skill 都应遵守以下执行链：

```text
GitHub Issue
  -> atomic-task-gate
  -> OpenSpec（需要规格化时）
  -> OpenCode（执行）
  -> OMO（规划 / 拆分 / review 增强）
  -> branch / PR / validation / review / record
```

3O 只能作为工具适配器，不能替代 GitHub Issue / PR、Owner Gate 或验证证据。

## 结论

当前 Skills 体系总体方向正确，但还不能说“每个 Skill 都已经完美可用”。更准确的状态是：

- 可作为项目内受控 Skill Pack 使用。
- 高风险 Skill 必须继续 restricted / owner-gate。
- P1 中列出的 5 个 Skill 应优先整改。
- `ui-ux-pro-max` 是当前最需要本地化改造的 Skill。
