---
name: wbs-reviewer
description: Canonical Huayan owner for the independent semantic quality review of WBS/Gate candidate and existing plans, producing a wbs-review-result verdict (revision / owner-gate / approved) without ever modifying the candidate plan or self-approving.
contract_version: "1"
ownership: wbs-quality-review
consumes: wbs-plan|parent-facts|wbs-governance-rule|sibling-corpus|canonical-facts
produces: wbs-review-result
handoff_to: wbs-planner|owner-gate|planning
---

# wbs-reviewer

## Purpose

对 `wbs-planner` 产出的 WBS/Gate **候选计划（wbs-plan）** 或既有第一层 WBS/Gate 结构，做**独立的语义质量审核**，输出 `wbs-review-result` 结论（revision / owner-gate / approved）。

本 Skill 是 `wbs-quality-review` 的唯一 Owner。它**不拆分**（不做 wbs-decomposition）、**不拆 Atomic Task DAG**（不做 task-decomposition）、**不判 claimability**、**不做 PR code review**、**不裁决 Product Version**。Reviewer 不修改 candidate plan，也不“自己审、自己通过”——需要修改时把结果交回 `wbs-planner` 修订。

## When to use

- 任务明确要求审核 candidate / existing WBS/Gate 的粒度、重复、遗漏、层级、责任或语义质量时；
- `wbs-planner` 已输出 `wbs-plan` 且 `review_required=true`，需进入独立复核时；
- Parent 收敛后需确认第一层工作项结构完整性、无重复、无遗漏时；
- 需判断候选工作项到底是 `WBS`、`Gate`、`Task` 还是 `Product Version` 的层级归属时。

只在 `plan` phase 由任务契约显式触发时加载；不进入 `implement` 默认链。PR code review 属于 `code-review`，与 WBS semantic review 是不同对象，不混淆。

## Inputs

| 输入 | 来源 | 要求 |
|---|---|---|
| `.agents/rules/wbs-governance.md` | 显式读取 | **执行任何 WBS review 前必须读取**；冻结 WBS/Gate/Atomic Task 语义、四问 Gate、二维 Artifact Coverage、同主题责任矩阵 |
| `wbs-plan`（候选计划） | `wbs-planner` / GitHub | 待审核的候选 WBS/Gate 工作项结构与每个候选字段 |
| Parent facts | Parent Issue / PR | Parent 的“完成后意味着什么 / 独立验收 / Scope / Out of Scope” |
| sibling WBS/Gate corpus | GitHub | 同父级兄弟工作项，用于横向重复/缺失判定 |
| approved/active Product Version facts | 定版规划/正式事实源 | 判断是否被误建/误升版本 |
| canonical-facts | 已生效文档/ADR/Schema/代码 | **仅判断边界与 Existing Implementation coverage**，不从代码倒推 WBS |
| regression corpus | 当前 V0.0 WBS/Gate Issues | 作为结构分类参考，不作为新事实源 |

## Outputs

`wbs-review-result`，至少包含：

```text
parent_completeness
per_item_verdicts
sibling_overlap_findings
missing_work_findings
vertical_responsibility_findings
artifact_coverage_findings
gate_vs_wbs_findings
revision_required
owner_gate_required
owner_gate_reason
approved_for_task_planning
```

逻辑（fail-closed）：

```text
revision_required = true        → approved_for_task_planning = false
owner_gate_required = true      → approved_for_task_planning = false
```

只有 `revision_required=false && owner_gate_required=false` 且语义审核通过，才可 `approved_for_task_planning=true`。Reviewer 不生成 Atomic Tasks。

## Steps

1. **读取 Rule 与 Parent 事实**：显式读取 `.agents/rules/wbs-governance.md`；读取 Parent 的成果、独立验收、Scope、Out of Scope。无法读取 Rule/Parent 时停止并回写缺口。
2. **Parent Completeness**：检查 Parent 目标是否全部有工作项承接；Parent 独立验收是否全部被覆盖；是否遗漏关键成果；是否存在孤立 WBS（无 downstream consumer）；是否把关键成果遗漏为“以后再说”。
3. **Horizontal Sibling Review**：逐项检查 duplicate deliverable、duplicate acceptance、overlapping responsibility、false split（可合并但被技术名词拆碎）、oversized WBS（一个 WBS 含多个独立验收目标）、action-only WBS（只是动作/文件修改/Task）、missing work、false dependency。对每个 WBS 给出唯一 `KEEP / MERGE_CANDIDATE / SPLIT_CANDIDATE / DEMOTE_TO_TASK_CANDIDATE`。
4. **Vertical Responsibility**：按 `Detailed Design → 怎么设计 / ADR → 为什么选择 / PoC → 是否可行 / Engineering Baseline → 如何正式落工程 / Gate → 证据是否足以 Pass/Block` 判断；**关键词相同不能直接判重复**，职责重叠才是重复。
5. **Gate vs WBS 分离**：识别 `Gate Work Item ≠ WBS Work Package`。若候选项唯一职责是 Evidence collection / admission decision / Pass / Block / Freeze Decision，必须指出 `Work Type should be Gate`，不得保留为 WBS。
6. **Existing Artifact Coverage**：按两维审核——Asset Role：`Authority`、`Input`、`Historical Evidence`、`Existing Implementation`；Coverage 为精确四项（`Conflicts / Obsolete` 是一个完整联合状态）：

```text
Coverage:
- Fully Covers
- Partially Covers
- Conflicts / Obsolete
- Missing
```

识别 `Existing Implementation ≠ Completed WBS`、`Historical Evidence ≠ Current Authority`。禁止用 A/B/C/D 单维分类；禁止拆成 5 个 Coverage 状态（不得把 `Conflicts` 与 `Obsolete` 拆成两个独立状态）；禁止把 Conflicts 与 Obsolete 用连字符组合成独立机器枚举名。
7. **Empty-content review**：识别空洞模板句及同类变体；Goal/Deliverable/Acceptance 缺少明确对象、成果、判据时不得通过。
8. **形成结论**：输出 `wbs-review-result`；根据发现设置 `revision_required` / `owner_gate_required` / `approved_for_task_planning`。

## Validation

- 已显式读取 `.agents/rules/wbs-governance.md`；
- 未修改 candidate plan；未自行把 revision 变成 approved；
- `revision_required=true` 或 `owner_gate_required=true` 时 `approved_for_task_planning=false`；
- 每个候选 WBS 给出唯一 `KEEP / MERGE_CANDIDATE / SPLIT_CANDIDATE / DEMOTE_TO_TASK_CANDIDATE`；
- Gate Work Item 未被保留为 WBS；存在则输出 `Work Type should be Gate`；
- Artifact Coverage 使用二维模型，未用 A/B/C/D 单维；
- 未生成 Atomic Tasks、未判 claimability、未裁决 Product Version；
- 发现需改 Product Version / architecture semantic / security boundary 时 `owner_gate_required=true`，且不由 Reviewer 自行裁决。

## GitHub write-back

`wbs-review-result` 写入 Issue/PR comment；含 parent_completeness、per_item_verdicts、sibling_overlap、missing_work、vertical_responsibility、artifact_coverage、gate_vs_wbs、revision_required、owner_gate_required(+reason)、approved_for_task_planning。正式结论只在 GitHub Issue/PR；聊天与工具草稿不是任务事实源。

## Contract

| 字段 | 值 |
|---|---|
| contract_version | 1 |
| ownership | wbs-quality-review |
| consumes | wbs-plan / parent-facts / wbs-governance-rule / sibling-corpus / canonical-facts |
| produces | wbs-review-result |
| handoff_to | wbs-planner / owner-gate / planning |

## Handoff

`wbs-review-result` 按 verdict 分支交接，Reviewer 不自行继续。三个 verdict 分支：

### Case R1 — Revision Required

```text
revision_required = true
approved_for_task_planning = false
handoff = wbs-planner
```

Reviewer 不修改 candidate plan；不直接进入 `planning`；不生成 Atomic Tasks。交回 `wbs-planner` 修订后须重新 review，不得“自己修、自己通过”。

### Case R2 — Owner Gate Required

```text
owner_gate_required = true
approved_for_task_planning = false
handoff = owner-gate
```

触发语义至少包括：Product Version change、architecture semantic change、security boundary change。Reviewer 不自行裁决这些语义，交由 `owner-gate`。

### Case R3 — Review PASS

```text
revision_required = false
AND
owner_gate_required = false
AND
semantic review = PASS
→
approved_for_task_planning = true
handoff = planning
```

Reviewer **不生成 Atomic Tasks**；Atomic Task DAG 由 `planning` 产生。

## Forbidden

- 拆分 candidate plan 或生成 Atomic Task DAG（wbs-decomposition / task-decomposition 分别归 wbs-planner / planning）；
- 判定单个 Task claimability（归 atomic-task-gate）；
- 对代码/PR 做 code review（归 code-review）；
- 自行裁决 Product Version / architecture semantic / security boundary（须 owner-gate）；
- 修改 candidate plan 后再自行“通过”，或把 revision 直接标成 approved；
- 因关键词相同就判定重复（须按责任 + Deliverable + Acceptance 判定）；
- 把 Gate Work Item 包装成 WBS，或把 WBS 误升格 Product Version；
- 用 A/B/C/D 单维作 Artifact Coverage（须二维）；
- 把 `Existing Implementation` / `Historical Evidence` 误判为 `Completed WBS` / `Current Authority`；
- 把示例/回归语料当第二套事实源；不复制完整产品/架构事实。

## Stop conditions

- 未读取或无法读取 `.agents/rules/wbs-governance.md`；
- Parent 事实不足（无完成后意味着什么 / 独立验收 / Scope）；
- 发现需改变 Product Version、架构语义、安全边界但无 owner-gate 授权；
- 无法为候选工作项确定事实 Owner、验收、deliverable 或 boundary；
- 需要创建/修改 WBS/Gate Issue 但无明确授权；
- 需要外部工具、凭据或自动化权限；
- 与既有 WBS/Gate/Issue 范围冲突。
