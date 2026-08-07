---
name: owner-gate
description: Record Owner/PO decisions for Huayan by forming precise decision requests, reading only real human authority, and emitting owner-gate-record with the frozen six-state conclusion. Never lets an AI Worker self-approve.
contract_version: "1"
ownership: owner-decision-recording
consumes: decision-request|owner-authority|risk-facts|task-state
produces: owner-gate-record
handoff_to: atomic-task-gate|branch-lifecycle|coding|validation|pr|release-executor
---

# owner-gate

## Purpose

执行 Huayan Owner Gate 记录流程：判断当前请求是否需要 Project Owner 或 PO 代理人工裁决，形成精确的 decision request，读取并记录真实 Owner/PO 决定，输出状态仅为冻结六态的 `owner-gate-record`。

## When to use

- 任务涉及安全边界（凭据、密钥、网络权限）。
- 任务引入外部依赖、MCP、webhook 或第三方服务。
- 任务修改架构核心或治理规则，或需判定许可证兼容性（GPL/Commercial）。
- 受保护分支、force-push、release 分支或共享历史重写。
- Issue/PR 标记 `needs-owner-gate`。

## Inputs

- `decision-request`：需要 Owner/PO 裁决的具体请求。
- `owner-authority`：真实 Owner/PO 的来源与授权边界。
- `risk-facts`：安全、合规、外部访问、架构相关风险事实。
- `task-state`：Issue/PR、分支、head、操作与批准边界。

## Outputs

`owner-gate-record`：状态（仅冻结六态之一）`not-required`/`pending`/`approved`/`approved-with-boundary`/`blocked`/`needs-clarification`、decision maker、GitHub source、批准边界、适用 Issue/PR/head 或操作、过期/失效条件。

## Contract

本 Skill 是 `owner-decision-recording` 的唯一 Owner，只产生 `owner-gate-record`。它判断当前请求是否需要 Owner/PO 权限，形成 decision request，读取并记录真实 Owner/PO 决定，输出冻结六态，并记录 decision maker、GitHub source、批准边界、适用 Issue/PR/head 或操作、过期/失效条件。

AI Worker 不得自行把 pending 变为 approved，不得以测试 PASS、无 finding、历史口头倾向或标签推断批准；任务/head/操作越过批准边界时必须重新 pending。本 Skill 不使用容易与 Validation 混淆的 PASS 结论。

## Steps

1. **判断是否需要 Gate**：检查是否涉及安全、外部访问、新依赖、架构/治理、受保护分支或历史重写。不涉及则输出 `not-required`。
2. **形成 decision request**：列出裁决请求、风险事实、批准边界、适用 Issue/PR/head 或操作。
3. **读取真实决定**：只读取真实 Owner/PO 决定（GitHub comment/PR review/明确书面批准），记录 maker 与来源；不以测试 PASS、无 finding、历史口头倾向或标签推断批准。
4. **记录 owner-gate-record**：用冻结六态输出并记录批准边界、适用对象、过期/失效条件；越过批准边界时重新输出 `pending`。
5. **回写并转交**：将 `owner-gate-record` 回写 GitHub Issue/PR，Chat reply 仅结论摘要。

## Validation

- 需 Gate 的变更已标记，有精确 decision request。
- 输出状态属冻结六态，未使用 PASS 等 Validation 结论。
- 已记录 decision maker 与 GitHub source。
- 批准边界与适用 Issue/PR/head 清晰。
- 无 Worker 自行升级 pending 为 approved，无伪造批准。
- 越过批准边界时已重新 pending。

## GitHub write-back

- `owner-gate-record` 写入对应 Issue/PR comment。
- 阻断项以 checklist 形式列出，附阻断原因。
- Chat reply 仅输出结论摘要（≤ 3 行）。

## Forbidden

- 不可自行批准需 Owner Gate 的事项，不可把 pending 自行升级为 approved。
- 不可提交 API 密钥、令牌、证书、密码、生产配置或客户数据。
- 不可在未获批准时引入外部依赖或执行授权操作。
- 不可使用 PASS / BLOCKED 等与 Validation 混淆的结论。
- 不可用测试 PASS、无 finding、历史口头倾向或标签推断批准。

## Stop conditions

- 安全相关变更未获 Owner/PO 批准。
- 外部依赖许可证不兼容（GPL-only / Commercial-only）。
- 治理规则或架构语义修改未获批准。
- 批准边界、decision maker 或 GitHub source 无法确认。

## Handoff

- Gate 结果需 Atomic Task Gate 复核 → `atomic-task-gate`。
- 授权后分支决策 → `branch-lifecycle`。
- 授权后继续实现 / 验证 → `coding` / `validation`。
- 授权后 PR 状态或合并 → `pr`。
- 授权后发布执行 → `release-executor`。
