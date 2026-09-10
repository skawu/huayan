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

管理 Huayan 唯一 delivery PR 生命周期：从安全 task branch 创建 Draft PR，维护 base/head、Issue/Work Goal、验证/Review/Owner evidence，并在授权下按 exact head 执行 squash merge。Correction / resume 必须继续原 PR；工具/UI/Connector 故障不得制造 replacement PR。本 Skill 不生成 Validation/Review 结论，不自行批准 Owner Gate。

## When to use

- task branch 已有 `commit-record`，需要创建第一份 Draft PR。
- 现有 PR 需要更新正文、证据或 Draft/Ready 状态。
- Review FAIL / correction / resume 后需要更新同一 PR head/evidence。
- 已有明确 merge authorization，需要按 expected head squash merge。

## Inputs

- `commit-record`：SHA、changed files、Issue/Work Goal、task branch。
- `validation-evidence`：绑定当前 exact head 的验证证据。
- `review-record`：绑定当前 exact head 的 Review 结果。
- `owner-gate-record`：Owner merge/边界授权。
- `git-policy`：Registry branch/PR/merge 规则。

## Outputs

`pr-record`：PR 编号、Draft/Ready/Merged 状态、base/head、Issue/Work Goal、验证/Review/Owner evidence 指针、merge SHA、source branch closure 状态。

## Contract

本 Skill 是 `pr-delivery-lifecycle` 的唯一 Owner，只产生 `pr-record`。它创建/维护唯一 Draft PR，按已有事实执行 Draft→Ready/Ready→Draft，并在明确授权下按 expected head 执行 squash merge。本 Skill 不自行生成 Validation/Review 结论，不自行批准 Owner Gate，未授权不合并。

## Ready gate

Ready 仅当：
- 当前 Issue/Work Goal 只有一个 OPEN delivery PR；
- 当前 head 与 validation-evidence、NO-BLOCKING-FINDINGS review-record 精确一致；
- 无未决 Owner Gate、依赖、范围、branch/ancestry/duplicate carrier 阻断。

Draft PR 可以在验证未完成时存在；Ready/merge 不可提前。

## Steps

1. **确认唯一 carrier**：读取 Issue、task branch、所有 OPEN PR。若同 Issue/Work Goal 已有 OPEN delivery PR，更新原 PR；禁止创建第二份。
2. **创建 Draft PR**：仅首次 carrier 不存在时创建 base=main Draft PR；body 含 Issue/Work Goal、Route、Owner Gate、base/head、范围、changed files、validation/review evidence 与 known limitations。
3. **Correction / resume**：Review FAIL 后继续原 branch + 原 PR，正常追加提交并刷新 exact-head evidence；不得换 PR 来逃避旧 Review/Result。
4. **状态变化**：Ready gate 满足才 Draft→Ready；新 head、新 blocker 或 evidence 失效时保持/转回 Draft。
5. **工具故障处理**：Draft→Ready/Ready→Draft/PR API 失败时保持当前 PR 状态并记录 BLOCK/HOLD，可切换等价 API/CLI 通道；不得创建“同代码 replacement PR”。
6. **Successor 例外**：只有明确 successor Work Goal、旧 PR 已 CLOSED、supersedes/carry-forward 事实完整且 machine one-open-PR 重新成立时，才允许创建新 carrier。
7. **授权合并**：只执行 `squash`，且必须提供与 live current head 相同的 `expected_head_sha` 及有效 Owner authorization；禁止 merge/rebase merge。
8. **Post-merge**：read-back MERGED/main ancestry，交 `branch-lifecycle` / `branch-cleanup` 收口 source branch，再完成 Issue closure。

## Validation

- one-Issue-one-active-branch、one-Issue-one-open-PR 成立。
- PR base=main，head=当前 task branch；correction/resume 未换 carrier。
- Ready 时 validation/review 均绑定 live exact head。
- merge method=`squash`，`expected_head_sha == live head`，Owner authorization 有效。
- post-merge 有 merge SHA、Issue/Work Goal 状态和 source branch closure/read-back。

## GitHub write-back

- PR URL、head、validation/review/owner evidence、Ready/merge/closure 状态回写 Issue/PR。
- Chat 仅摘要，不替代 canonical GitHub 记录。

## Forbidden

- 引用不存在的 Issue/Work Goal。
- 同一 Issue/Work Goal 同时创建第二 OPEN delivery PR。
- 因 Draft→Ready、Connector、UI 或 API 故障创建 replacement PR。
- correction/resume 改用新 branch/PR，除非已形成明确 successor Work Goal 且旧 carrier 关闭。
- force-push 修改已发布 branch。
- 未满足 Ready gate 时宣称 Ready。
- 未授权 merge，或使用 merge/rebase 方法进入 main。

## Stop conditions

- 无关联 Issue/Work Goal，或 branch identity 不清。
- 同 Issue/Work Goal 存在第二 OPEN PR / 第二 active branch。
- 当前 head 与 validation/review evidence 不一致。
- Owner Gate、依赖、范围、Review blocker 未闭合。
- merge authorization 缺失、expected head 无法固定或 live head 已漂移。
- 继续需要 force/history rewrite、冲突解决或 bypass policy。

## Handoff

- 需只读 pre-merge 审查 → `code-review`。
- 授权/依赖/范围/阻断决策 → `owner-gate`。
- 合并后 branch disposition → `branch-lifecycle`。
- `safe-delete` source branch 需实际删除 → `branch-cleanup`。
