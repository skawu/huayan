---
name: wbs-planner
description: Canonical Huayan owner for decomposing an approved Product Version / Technical Baseline / Parent Capability into a first-layer WBS and Gate candidate plan.
contract_version: "1"
ownership: wbs-decomposition
consumes: parent-facts|wbs-governance-rule|product-architecture-design-facts|sibling-corpus|machine-facts
produces: wbs-plan
handoff_to: wbs-reviewer
---

# wbs-planner

## Purpose

把已批准的 `Product Version / Technical Baseline / Feature / Capability / TD` 拆分为第一层 WBS Work Packages 与 Gate Work Items 的 **候选计划（candidate plan）**。

本 Skill 是"从产品/技术基线下沉为第一层工作项结构"的唯一 Owner。它不替代 `planning`（不拆 Atomic Task DAG），不判定 claimability，不创建正式 WBS/Gate Issue，也不自动进入 Atomic Task Planning。

## When to use

- 任务要求从已批准 Product Version / Technical Baseline / Parent Capability **创建、修订或重构**第一层 WBS/Gate candidate plan 时；
- Parent 需要先形成第一层工作项结构、再进入下游实现计划时；
- 需要在 WBS 与 Gate 之间做出语义区分（哪些是工作包、哪些是 Pass/Block 判定）；
- 根据已经存在的 `wbs-reviewer` review result 对计划进行 **revision** 时。

只在 `plan` phase 由任务契约显式触发时加载；不进入 `implement` 默认链。

**禁止**：对已有 WBS 做独立语义质量审核属于 `wbs-reviewer`（#1462，ownership=`wbs-quality-review`），不得由 `wbs-planner` 代替。

## Inputs

| 输入 | 来源 | 要求 |
|---|---|---|
| `.agents/rules/wbs-governance.md` | 显式读取 | **执行任何 WBS planning 前必须读取**；冻结 WBS/Gate/Atomic Task 语义、四问 Gate、二维 Artifact Coverage、同主题责任矩阵 |
| Parent Issue / PR | GitHub | 完成后意味着什么、独立验收、Scope、Out of Scope |
| approved Product Version / Technical Baseline facts | 定版规划/正式事实源 | 产品能力边界，不据此改产品版本 |
| canonical product / architecture / design facts | 已生效文档/ADR | 仅用于判断边界，不作为 WBS 来源 |
| sibling WBS / Gate corpus | GitHub | 防止重复、冲突与缺失 |
| machine facts | 代码/Schema/CMake/测试 | **仅用于判断 Existing Implementation coverage**，不从代码倒推 WBS |

## Outputs

- 第一层工作项候选计划（`wbs-plan`），区分 `WBS Candidate` 与 `Gate Candidate`；
- 每个候选 WBS 的：Parent / Authority / Existing Artifact Coverage（二维）/ 关键问题 / Scope / Out of Scope / Deliverables / Independent Acceptance / Downstream Consumer / Dependencies / Boundary Classification；
- 候选 WBS DAG（只到第一层，不拆 Atomic Task DAG）；
- `review_required = true`：计划必须交给 `wbs-reviewer` 独立复核；
- 未授权时仅输出可审查候选计划，不创建任何 WBS/Gate Issue。

## Steps

1. **Parent Meaning**：读取 Parent 的"完成后意味着什么 / 独立验收 / Scope / Out of Scope"；不从代码目录、已有类或开发者数量反推 WBS。
2. **Independent Outcomes**：识别 Parent 必须形成的独立成果；不机械"一模块一 WBS、一文件一 WBS、一 PR 一 WBS、一个 Agent 一 WBS"。
3. **Candidate Work Items**：区分 `WBS Candidate`（产生独立工作成果）与 `Gate Candidate`（只收集 Evidence 并形成 Pass/Block Decision）；**Gate Candidate 不得包装成 WBS**。
4. **Four-question Gate**：每个 WBS Candidate 执行 ① 能否独立验收 ② 合并后是否仍保持独立目的 ③ 是否包含多个独立验收目标 ④ 是成果还是动作；输出 `KEEP / MERGE_CANDIDATE / SPLIT_CANDIDATE / DEMOTE_TO_TASK_CANDIDATE`。
5. **Horizontal Review**（**planner self-check**）：对候选结构做明显的 sibling overlap、missing work、duplicated deliverable、orphan result、false dependency 自检。这是 **planner self-check**，**不是** `wbs-quality-review`；最终独立语义审核仍由 `wbs-reviewer`（#1462）完成，`wbs-planner` 不自行通过自己的计划。
6. **Vertical Responsibility**：按 `Detailed Design → 怎么设计 / ADR → 为什么选 / PoC → 是否可行 / Engineering → 如何落工程 / Gate → 是否允许通过` 判断边界；关键词相同不代表重复。
7. **DAG**：输出第一层工作项 DAG（允许 WBS→WBS、WBS→Gate、Gate→downstream decision）；**不输出 Atomic Task DAG**。

## Validation

- 已显式读取 `.agents/rules/wbs-governance.md`；
- 未从代码/类/开发者数量倒推 WBS；
- 每个候选 WBS 有完整字段（Parent/Authority/Coverage/关键问题/Scope/Out of Scope/Deliverables/Independent Acceptance/Downstream/Dependencies/Boundary）；
- Existing Artifact Coverage 使用二维模型（Asset Role × Coverage），不使用 A/B/C/D 单维分类；
- WBS 与 Gate 区分正确，无 Gate 包装成 WBS；
- 四问 Gate 对每个候选输出唯一分类；
- DAG 无环且只到第一层，无 Atomic Task DAG；
- `review_required = true` 已标记；
- 未创建正式 WBS/Gate Issue、未进入 Atomic Task Planning（在 `wbs-reviewer` 未建立前）。

## GitHub write-back

推荐输出字段：`wbs-plan` 候选清单（含 WBS Candidate / Gate Candidate 区分）、每项二维 Artifact Coverage、Boundary Classification、第一层 DAG、`review_required=true`、是否获授权创建。

正式计划只在 GitHub Issue/PR；聊天与工具草稿不是任务事实源。

## Contract

| 字段 | 值 |
|---|---|
| contract_version | 1 |
| ownership | wbs-decomposition |
| consumes | parent-facts / wbs-governance-rule / product-architecture-design-facts / sibling-corpus / machine-facts |
| produces | wbs-plan |
| handoff_to | wbs-reviewer |

## Handoff

`wbs-plan` 必须交给 `wbs-reviewer`（#1462）做独立复核。**在 #1462 merged-main 前**，本 Skill 的产物只作为 **candidate plan**：不得自动创建正式 WBS/Gate Issue，不得进入 `planning` 的 Atomic Task DAG。正式 handoff wiring 是 #1462 必须完成的 activation step。

## Forbidden

- 把 Product Version 当 WBS，或把技术任务数量当版本数量；
- 把文件修改、类实现、CMake 变更等动作直接当 WBS；
- 使用空洞模板句代替实质 Goal/Deliverable/Acceptance；
- 机械"一模块一 WBS / 一文件一 WBS / 一 PR 一 WBS / 一个 Agent 一 WBS"；
- 因关键词相同就判定重复；
- 未分析 Artifact Coverage 就把已有代码/文档当作 WBS 已完成；
- 直接用 `A/B/C/D` 作 Artifact Coverage 分类（须用二维模型）；
- 把 Gate Candidate 包装成 WBS；
- 直接输出 claimable Atomic Task；
- 直接创建实现分支或 PR；
- 在 `wbs-reviewer` 未建立时自动创建正式 WBS/Gate，或把手动交接改写为直接 `handoff_to = planning` 绕过独立审核；
- 对已有 WBS 做独立语义质量审核、判断已有 WBS 是否重复、或对 KEEP/MERGE/SPLIT 作最终审核批准——这些属于 `wbs-reviewer`（#1462），不得由 `wbs-planner` 代替；本 Skill 不做"自己拆、自己审、自己通过"。

## Stop conditions

- 未读取或无法读取 `.agents/rules/wbs-governance.md`；
- Parent 事实不足（无完成后意味着什么 / 独立验收 / Scope）；
- 需要改变产品版本、模型、架构、UX、安全、权限或标签体系；
- 无法形成无环第一层 DAG；
- 候选工作项无法确定事实 Owner、验收、deliverable 或 boundary；
- 与既有 WBS/Gate/Issue 范围冲突；
- 请求创建 WBS/Gate Issue 但无明确授权；
- `wbs-reviewer` 尚未建立却要求产出正式 WBS 结构（此时只输出 candidate plan 并标记 `review_required=true`）；
- 需要外部工具、凭据或自动化权限。
