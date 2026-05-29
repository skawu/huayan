---
name: audit
description: Audit AI Agent outputs for traceability, gateway compliance, scope fidelity, and evidence completeness against Huayan governance standards.
---

## Purpose

对 AI Agent（Worker、PO 代理等）的执行输出进行审计，确保每个任务的执行路径可追溯、符合网关（Atomic Task Gate、Owner Gate）要求、范围无漂移、证据链完整。审计结果作为持续改进和合规证据。

## When to use

- 任务完成标记 `completed` 后需要审计归档。
- PO 要求对 Worker 执行结果进行合规抽查。
- 发现执行异常需要回溯问题根因。
- 项目治理周期性审计（如里程碑审计）。

## Inputs

| 输入 | 来源 | 说明 |
|---|---|---|
| GitHub Issue | `gh issue view` | 任务源头和完成状态 |
| GitHub PR | `gh pr view` | 代码变更记录 |
| 执行日志 | Issue/PR comments | 步骤记录和证据 |
| 治理规范 | `.agents/rules/`、`AGENTS.md` | 合规基准 |

## Outputs

| 产出 | 路径/形式 | 说明 |
|---|---|---|
| 审计报告 | GitHub Issue comment | 逐项合规检查结果 |
| 不合规项清单 | Issue comment | 每项问题、严重度和修复建议 |
| 审计结论 | Issue comment | PASS / NEEDS-REWORK / BLOCKED |

## Steps

1. **来源追溯**：确认执行起点为 GitHub Issue，范围与 Action Plan 一致。
2. **网关合规**：检查 Atomic Task Gate（是否直接开发了 epic/parent）和 Owner Gate（是否跳过裁决）。
3. **范围保真**：对比 Issue 范围和实际变更文件，检查范围漂移。
4. **证据完整性**：检查构建、测试、编码检查的验证证据是否存在且分类正确。
5. **生命周期合规**：检查 PR merged-main、源分支删除、Issue completed 状态。
6. **回写完整性**：检查 claimed、result、验证证据是否写回 GitHub，chat 是否仅作指针。
7. **QA 验证**：审计结论自身是否可被第三方复现（所有检查点有 GitHub 事实支撑）。

## Validation

- 所有检查点均有 GitHub 事实链接
- 审计结论明确（PASS / NEEDS-REWORK / BLOCKED）
- 不合规项附严重度和修复建议
- 审计报告写入对应 Issue comment

## GitHub write-back

- 审计报告写入对应 Issue comment（或新建独立审计 Issue）。
- 不合规项逐条列出，附 GitHub 链接作为证据。
- Chat reply 仅输出审计结论摘要（≤ 3 行）。

## Forbidden

- 不可跳过任意审计检查点。
- 不可仅凭 chat 记录做出审计结论（必须以 GitHub 为准）。
- 不可对不合规项自行修复（审计只报告，修复需另建 Issue）。
- 不可修改被审计的 Issue/PR 来掩盖问题。

## Blocked conditions

- 被审计的 Issue/PR 信息不完整，无法追溯。
- 治理规范缺失对应条款，无法判定合规性。
- 审计发现需要 Owner 裁决但未响应。
- 证据链断裂无法形成完整审计结论。
