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

管理 Huayan Pull Request 交付生命周期：将安全任务分支推送到远端并创建 Draft PR，维护标题、body、base/head、Issue 链接和证据指针；按已有事实执行 Draft→Ready/Ready→Draft；仅在明确 Owner/PO/standing authorization 下按 expected head 执行 squash merge，输出 `pr-record`。本 Skill 不生成 Validation/Review 结论，不自行批准 Owner Gate，未授权不合并。

## When to use

- 变更已形成 `commit-record` 且需创建 PR。
- 需将验证证据、变更说明回写 PR。
- 需根据已有事实检查并维护 PR 状态。

## Inputs

- `commit-record`：提交 SHA、message、changed files、关联 Issue。
- `validation-evidence`：最新 head 的验证结果与证据指针。
- `review-record`：`code-review` 输出。
- `owner-gate-record`：Owner/PO 决定或 standing authorization。
- `git-policy`：Registry 冻结的分支、PR、merge 规则。

## Outputs

`pr-record`：PR 编号、状态、base/head、merge 授权来源与 expected head SHA、merge SHA、Issue 关闭状态、源分支状态、回写摘要。

## Contract

本 Skill 是 `pr-delivery-lifecycle` 的唯一 Owner，只产生 `pr-record`。它推送安全任务分支并创建 Draft PR，维护标题、body、base/head、Issue 链接和证据指针；按已有事实执行 Draft→Ready/Ready→Draft；在明确授权下按 expected head 执行 squash merge。本 Skill 不自行生成 Validation/Review 结论，不自行批准 Owner Gate，未授权不合并。

## Ready gate

Ready 只在以下事实同时满足时执行：最新 head 有有效 `validation-evidence`、有 `NO-BLOCKING-FINDINGS` `review-record`、无未决 Owner Gate/依赖/范围/开放 review 阻断、PR 事实完整。创建 Draft PR 不要求所有验证 PASS；Ready 与 merge 必须满足冻结条件。

## Steps

1. **确认提交与分支**：结合 `commit-record` 与 `branch-state` 确认分支安全、变更已提交。
2. **推送并创建 Draft PR**：推送安全任务分支，创建 base=main 的 Draft PR 并关联 Issue。PR body 至少含 `Closes #<issue>`、Route/Validation profile、Owner Gate 状态、base/head、changed files 与范围摘要、validation-evidence、review-record、known limitations/pre-existing 分类。
3. **维护 PR 事实**：随 head 更新回写验证证据、范围摘要和证据指针；保持 PR 与 Issue 证据交叉引用完整不重复。
4. **按证据执行状态变化**：仅当 Ready gate 全部满足时执行 Draft→Ready；出现新阻断或 head 变化则 Ready→Draft 或保持现状。
5. **授权合并**：仅在明确 Owner/PO/standing authorization 下按固定 expected head SHA 执行 squash merge；合并后验证 Issue 关闭和源分支删除状态。
6. **输出 pr-record 并回写**：输出 PR 编号、状态、base/head、merge 授权、merge SHA、Issue 关闭和源分支状态；Chat reply 仅 PR URL 与状态摘要。

## Validation

- PR body 包含 `#<issue-number>` 引用与冻结字段。
- 最新 head 有验证证据与 review-record，或已记录缺口。
- Ready 变化只发生在 Ready gate 全部满足时。
- 合并只在授权与 expected head 下执行，且已固定 head SHA。
- PR 状态为 `OPEN`，且未在未授权时 Ready/merge/close。

## GitHub write-back

- PR 创建或更新后，PR URL 回写到 Issue comment。
- 验证证据、review-record、owner-gate 状态写入 PR body 或 comment。
- Chat reply 仅输出 PR URL 和状态摘要。

## Forbidden

- 不可引用不存在的 Issue。
- 不可自行生成 Validation/Review 结论，不可自行批准 Owner Gate 或未授权合并。
- 不可 force-push 修改已推送分支。
- 不可在 Ready gate 未满足时宣称 Ready。

## Stop conditions

- 无关联 Issue（每个 PR 必须引用 Issue）。
- 最新 head 无有效验证证据或 review-record。
- 存在未决 Owner Gate、依赖、范围或开放 review 阻断。
- 合并授权缺失或 expected head 无法固定。

## Handoff

- PR 需要只读 pre-merge 审查 → `code-review`。
- 授权 / 依赖 / 范围 / 阻断决策 → `owner-gate`。
- 合并后验证源分支状态 → `branch-lifecycle`。
- 源分支未自动删除 → `branch-cleanup`。
