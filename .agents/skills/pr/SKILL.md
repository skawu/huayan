---
name: pr
description: Manage the full GitHub Pull Request delivery lifecycle for Huayan: push a safe task branch, create a Draft PR, maintain evidence pointers and Issue linkage, and perform Ready/squash-merge execution only under frozen evidence and explicit authorization.
contract_version: "1"
ownership: pr-delivery-lifecycle
consumes: commit-record|validation-evidence|review-record|owner-gate-record|git-policy
produces: pr-record
handoff_to: code-review|owner-gate|branch-lifecycle|branch-cleanup
---

# pr

## Purpose

管理 Huayan Pull Request 交付生命周期：推送安全任务分支并创建 Draft PR，维护标题、body、base/head、Issue 链接和证据指针；按已有事实执行 Draft→Ready/Ready→Draft；仅在明确授权下按 canonical merge method 与固定 expected head 执行 merge，输出 `pr-record`。不生成 Validation/Review 结论，不自行批准 Owner Gate，未授权不合并。

## When to use

- 变更已形成 `commit-record` 且需创建 PR。
- 需将验证证据、变更说明回写 PR。
- 需根据已有事实检查并维护 PR 状态。

## Inputs

- `commit-record`：提交 SHA、message、changed files、关联 Issue 与分支事实。
- `validation-evidence`：最新 head 的验证结果与证据指针。
- `review-record`：`code-review` 输出。
- `owner-gate-record`：Owner/PO 决定或 standing authorization。
- `git-policy`：Registry 冻结的分支、PR、merge 规则。

## Outputs

`pr-record`：PR 编号、状态、base/head、merge 授权来源与 expected head SHA、merge SHA、Issue 关闭状态、源分支状态、回写摘要。

## Contract

本 Skill 是 `pr-delivery-lifecycle` 的唯一 Owner，只产生 `pr-record`。它推送安全任务分支并创建 Draft PR，维护标题、body、base/head、Issue 链接和证据指针；按已有事实执行 Draft→Ready/Ready→Draft；在明确授权下按 canonical merge method 与固定 expected head 执行 merge。本 Skill 不自行生成 Validation/Review 结论，不自行批准 Owner Gate，未授权不合并。

## Ready gate

Ready 仅当：最新 head 有有效 `validation-evidence` 与 `NO-BLOCKING-FINDINGS` `review-record`、无未决 Owner Gate/依赖/范围/阻断、PR 事实完整时执行。创建 Draft PR 不要求所有验证 PASS；Ready 与 merge 必须满足冻结条件。

## Base / merge matrix（F28 #2812）

| class | base | merge method | 说明 |
|---|---|---|---|
| `feature/*` | `develop` | merge / no-ff 等价 | ordinary Atomic Task 的正常路径；不作为 universal main 路径 |
| `release/*` | `main` | merge / no-ff 等价 | 从已验收 develop candidate 出 |
| `hotfix/*` | `main` | merge / no-ff 等价 | 从 fresh main 出 |
| controlled sync | `develop` | merge / no-ff 等价 | 受控 `main -> develop` 收口边 |

- **不存在 universal `base=main`**，也**不存在 universal squash**：base 与 merge method 都由分支 class 与 `git_policy`（`branch_edges` / `canonical_merge_method` / `forbidden_merge_methods`）决定。
- Ready/merge 不允许简化：Ready 要求 exact validation + exact review + 无阻断；merge 要求 semantic merge eligibility + expected head + 明确授权的 Owner action。
- 本 Skill 不生成 Review / Acceptance / Owner decision。grandfathered 旧 carrier 必须**显式列名**，不得按前缀自动套用新 class 规则。

## Steps

1. **确认提交与分支**：使用 `commit-record` 中已记录的分支名、changed files、提交 SHA 与关联 Issue，并核对 `git-policy` 的分支命名与保护规则，确认分支安全、变更已提交（本 Skill 不直接读取 `branch-state`）。
2. **推送并创建 Draft PR**：推送安全任务分支，按 class 创建 base 正确的 Draft PR（`feature/*` → `develop`；`release/*`/`hotfix/*` → `main`）并关联 Issue；PR body 含 `Closes #<issue>`、Route/Validation profile、Owner Gate 状态、base/head、changed files 与范围、validation-evidence、review-record、known limitations。
3. **维护 PR 事实**：随 head 更新回写验证证据、范围摘要和证据指针，保持与 Issue 交叉引用完整。
4. **按证据执行状态变化**：仅当 Ready gate 满足时 Draft→Ready；出现新阻断或 head 变化则 Ready→Draft 或保持现状。
5. **授权合并**：仅在明确授权下，且 semantic merge eligibility（含 review/validation exact head、required Authority latest disposition、Acceptance exact head、branch edge、merge method）PASS 时，按固定 expected head SHA 执行 `git_policy.canonical_merge_method`（merge / no-ff 等价，**不是** squash）；合并后验证 Issue 关闭和源分支删除状态。
6. **输出 pr-record 并回写**：输出 PR 编号、状态、base/head、merge 授权、merge SHA、Issue 关闭和源分支状态；Chat reply 仅 PR URL 与状态摘要。

## Validation

按阶段验收：

- **Draft/Ready**：PR 为 `OPEN`；body 含 `#<issue>` 与冻结字段；最新 head 有验证证据与 review-record 或已记录缺口；Ready 只在 gate 满足时发生。
- **post-merge**：PR 为 `MERGED`/`CLOSED`；`pr-record` 含 merge SHA、Issue 关闭与源分支状态；合并只在授权与 expected head 下执行。
- 全程未在未授权时 Ready/merge/close。

## GitHub write-back

- PR URL 回写 Issue comment；验证证据、review-record、owner-gate 状态写入 PR body 或 comment；Chat reply 仅 PR URL 与状态摘要。

## Forbidden

- 不可引用不存在的 Issue。
- 不可自行生成 Validation/Review 结论，不可自行批准 Owner Gate 或未授权合并。
- 不可 force-push 修改已推送分支，不可在 Ready gate 未满足时宣称 Ready。

## Stop conditions

- 无关联 Issue。
- 最新 head 缺有效验证证据或 review-record：只阻断 Ready/merge，不阻断创建或维护 Draft PR。
- 存在未决 Owner Gate、依赖、范围或开放 review 阻断。
- 合并授权缺失或 expected head 无法固定。

## Handoff

- 需只读 pre-merge 审查 → `code-review`。
- 授权/依赖/范围/阻断决策 → `owner-gate`。
- 合并后验证源分支状态 → `branch-lifecycle`。
- 源分支未自动删除 → `branch-cleanup`。
