# Huayan Skills 专项审查清单（2026-06-16）

> Status: draft
> Language: CN
> Maintainer: Project Owner
> Issue: #686
> Depends on: #681, #683

本文记录 Huayan 当前 31 个 `.agents/skills/*/SKILL.md` 的首轮治理审查结论。

本轮目标不是批量重写 Skill，而是先形成可执行整改清单，避免一次性修改 31 个文件造成治理噪声。

---

## 1. 审查口径

依据 `skill-governance-standard.md`，active / restricted Skill 应逐步统一包含：

- Purpose
- When to use
- Inputs
- Steps
- Outputs
- Validation
- Forbidden
- Blocked conditions

本轮审查同时关注：

- 是否可能越权修改 main。
- 是否可能绕过 Issue / PR / Owner Gate。
- 是否可能默认启用外部 Skill Pack、MCP、hooks、webhook。
- 是否存在自动合并、自动关闭 Issue、自动 release 风险。
- 是否需要明确 Validation 和 Forbidden。

---

## 2. 总体结论

| 项目 | 结论 |
|---|---|
| 当前 Skills 数量 | 31 |
| 当前总体状态 | 可保留，但格式未统一 |
| 是否建议立即删除 | 否 |
| 是否建议全部 active | 否 |
| 是否建议批量重写 | 否 |
| 下一步 | 分批补齐章节、验证和禁止项 |

总体判断：

1. 31 个 Skill 可以先全部纳入治理，不建议直接删除。
2. 高风险 Skill 必须维持 restricted / owner-gate，不得降级。
3. 多数 Skill 需要补齐统一章节，尤其是 Validation、Forbidden、Blocked conditions。
4. 外部来源或设计资产类 Skill 需要单独审查素材、许可证和输出归属。
5. 发布、分支、OpenCode、OMO、Owner Gate 相关 Skill 不得自动执行。

---

## 3. 逐项审查表

| Skill | Registry 风险 | 首轮结论 | 整改建议 |
|---|---|---|---|
| atomic-task-gate | medium | 保留 | 补齐统一章节；明确仅做判定和回写，不直接改文件。 |
| audit | high | restricted 保留 | 强化审计证据格式；禁止替代 Owner / reviewer 裁决。 |
| branch-cleanup | high | restricted 保留 | 强化已合并 PR 源分支前置条件；禁止清理未合并分支。 |
| branch-lifecycle | high | restricted 保留 | 明确不得直接推 main；补充分支创建、同步、清理边界。 |
| code-review | medium | 保留 | 补齐 Outputs / Validation；明确只评审 PR 范围。 |
| coding | high | restricted 保留 | 强化 Issue scope、Owner Gate、验证要求；禁止越权扩大修改。 |
| context-pruning | low | 保留 | 明确不得改变事实源；补齐 Outputs。 |
| debug-radar | medium | 保留 | 增加复现证据、日志证据、回归验证要求。 |
| docs-migration | medium | 保留 | 明确窄范围迁移；补齐链接检查和编码检查。 |
| docs-whisperer | low | 保留 | 明确只做文档审阅，不做制度裁决。 |
| git-commit | medium | restricted 保留 | 禁止直接提交 main；明确只生成提交信息或提交草案。 |
| issue-gardener | medium | restricted 保留 | 明确标签和状态变更必须来源于 GitHub 元数据，不得全文误判。 |
| issue-splitter | low | 保留 | 明确只输出拆分建议，不直接执行所有子任务。 |
| issue-triage | low | 保留 | 补齐输入字段；明确接手前分流边界。 |
| light-omo-workflow | high | restricted 保留 | 维持 Owner Gate；禁止高自治模式、自动修复循环和自动合并。 |
| local-validation | medium | 保留 | 明确验证失败分类；要求回写 PASS / FAIL / NOT-RUN。 |
| omo-review | high | restricted 保留 | 维持 Owner Gate；明确 OMO 只做受控复核。 |
| opencode-execution | high | restricted 保留 | 维持 Owner Gate；明确 Issue scope、diff、validation 和回写要求。 |
| owner-gate | owner-gate | 保留 | 明确只能记录和执行裁决，不得自批。 |
| planning | low | 保留 | 补齐 Outputs；明确计划必须回写 Issue / PR。 |
| pr | high | restricted 保留 | 明确不得自动合并；补齐 PR body 和验证证据检查。 |
| pr-narrator | low | 保留 | 明确只生成描述，不改变代码和状态。 |
| qt-cmake-qml-debug | medium | 保留 | 补充 Qt/CMake/QML 验证命令和失败分类。 |
| release-executor | owner-gate | restricted 保留 | 维持 Owner Gate；禁止自动 release。 |
| repo-cartographer | low | 保留 | 明确只做结构映射，不得作为事实源替代 GitHub。 |
| retrospective-bot | low | 保留 | 明确只做复盘总结，不改 Issue / PR 状态。 |
| screen-recording | medium | restricted 保留 | 补充素材、隐私、路径和归档要求。 |
| screenshot-capture | medium | restricted 保留 | 补充素材、隐私、路径和归档要求。 |
| spec-aligner | medium | 保留 | 明确对齐规格，不修改 canonical 规格事实源。 |
| ui-ux-pro-max | medium | restricted 保留 | 外部来源 / 设计资产需单独审查许可证、素材权属和输出边界。 |
| validation | medium | 保留 | 作为通用验证 Skill 保留；补齐失败分类和回写格式。 |

---

## 4. 优先整改分组

### P1：必须先整改

- `owner-gate`
- `release-executor`
- `opencode-execution`
- `omo-review`
- `light-omo-workflow`
- `branch-lifecycle`
- `branch-cleanup`
- `pr`
- `coding`
- `audit`

原因：这些 Skill 影响执行边界、分支、PR、发布、外部工具或 Owner Gate。

### P2：应尽快统一格式

- `local-validation`
- `validation`
- `debug-radar`
- `qt-cmake-qml-debug`
- `issue-gardener`
- `spec-aligner`
- `docs-migration`
- `ui-ux-pro-max`
- `screen-recording`
- `screenshot-capture`

原因：这些 Skill 影响验证、素材、审查或状态变更，需要明确输入输出和禁止项。

### P3：格式补齐即可

- `planning`
- `issue-splitter`
- `issue-triage`
- `context-pruning`
- `repo-cartographer`
- `docs-whisperer`
- `pr-narrator`
- `retrospective-bot`
- `code-review`
- `git-commit`
- `atomic-task-gate`

原因：多数为计划、审阅、上下文、描述或辅助类 Skill，风险较低，但仍需统一章节。

---

## 5. 不合格判定

以下情况出现任一项，应在后续 PR 中修正或降级：

- 缺少 Validation。
- 缺少 Forbidden。
- 缺少 Blocked conditions。
- 未说明输入事实源。
- 未说明输出回写位置。
- 允许直接推 main。
- 允许自动合并、自动关闭 Issue 或自动 release。
- 允许默认启用外部 Skill Pack、MCP、hooks、webhook。
- 将 `.omo/`、聊天内容或工具输出作为 canonical 事实源。

---

## 6. 后续执行建议

建议按以下顺序开 PR：

1. P1 高风险 Skill 格式补齐。
2. P2 验证 / 设计 / 素材 / 状态变更类 Skill 格式补齐。
3. P3 辅助类 Skill 格式补齐。
4. `check_agent_assets.py` 增加 Skill 章节完整性检查。
5. CI smoke 接入 advisory。

---

## 7. 本轮完成定义

本轮完成后，不代表 31 个 Skill 已全部合格；只代表：

- 31 个 Skill 已被纳入审查清单。
- 每个 Skill 有首轮治理结论。
- 已识别 P1 / P2 / P3 整改分组。
- 后续可以按小 PR 分批整改。
