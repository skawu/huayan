---
name: owner-gate
description: Apply Owner Gate review for Huayan: security risks, external access, compliance decisions, and architecture-level approvals that require human authority.
---

## Purpose

执行 Huayan Owner Gate 审查流程，识别需要 Project Owner 或 PO 代理人工裁决的安全、合规、外部访问、架构级决策，确保 AI Worker 不越权自主决定关键事项。

## When to use

- 任务涉及安全边界（凭据、密钥、API 令牌、网络权限）。
- 任务引入外部依赖、MCP 服务器、webhook 或第三方服务。
- 任务修改架构核心模块或治理规则。
- 任务需要判定许可证兼容性（GPL/Commercial）。
- Issue 或 PR 标记了 `needs-owner-gate` 标签。

## Inputs

| 输入 | 来源 | 说明 |
|---|---|---|
| GitHub Issue/PR | `gh issue view` / `gh pr view` | 待审查的任务 |
| 变更内容 | `git diff` / PR files | 涉及的具体变更 |
| 项目治理规范 | `.agents/rules/`、`AGENTS.md` | 安全边界和合规标准 |
| 外部依赖声明 | CMake/packages | 新增的第三方库 |

## Outputs

| 产出 | 路径/形式 | 说明 |
|---|---|---|
| Owner Gate 审查结论 | GitHub Issue/PR comment | PASS / BLOCKED / NEEDS-CLARIFICATION |
| 阻断项清单 | Issue comment | 每项阻断原因和所需裁决 |
| 批准记录 | Issue comment | Owner/PO 的批准标记 |

## Steps

1. 读取 Issue/PR，检查是否涉及安全边界（凭据、密钥、令牌、证书、密码、生产配置）。
2. 检查是否引入外部访问（MCP 服务器、webhook、网络权限、第三方 API）。
3. 检查是否引入新依赖及其许可证兼容性（GPL-only、Commercial-only）。
4. 检查是否修改架构核心模块（启动链路、通信协议、数据模型）。
5. 若任意检查项触发阻断，标记 `needs-owner-gate` 并在 Issue/PR 中明确列出阻断原因和所需裁决。
6. **QA 验证**：确认所有阻断项已记录、未自行裁决。

## Validation

- 所有安全相关变更已标记
- 所有外部依赖已列出并标注许可证
- Owner Gate 结论已写入对应 Issue/PR comment
- 无 Worker 自行裁决的安全/合规事项

## GitHub write-back

- Owner Gate 审查结论写入对应 Issue/PR comment。
- 阻断项以 checklist 形式列出，附阻断原因。
- Chat reply 仅输出审查结论摘要（≤ 3 行）。

## Forbidden

- 不可自行批准需要 Owner Gate 的事项。
- 不可提交 API 密钥、令牌、证书、密码、生产配置或客户数据。
- 不可在未获批准时引入外部依赖。
- 不可跳过许可证兼容性检查。

## Blocked conditions

- 安全相关变更未获 Owner/PO 批准。
- 外部依赖许可证不兼容（GPL-only / Commercial-only）。
- 治理规则修改未获批准。
- Owner Gate 裁决未完成即推进开发。
