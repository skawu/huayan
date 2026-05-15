# Huayan Owner Gate Skill

## Description

Huayan Owner Gate 触发与停止规则。deepseek-tui / 本地 AI Worker 在执行 Huayan 任务时，必须先判断是否需要 Project Owner 裁决。

## Owner Gate Triggers

命中以下任一情况，必须停止自动推进并回写 GitHub，等待 Owner Gate：

- 产品方向变化。
- 关键技术路线变化。
- Runtime / Designer 主路径高风险变更。
- workflow 权限扩大或 GitHub Actions 安全边界变化。
- Secret / Token / Webhook / 凭据相关变更。
- 删除分支。
- 批量关闭 Issue。
- 修改 milestone 或版本计划。
- AI 预算超限或需要切换高成本模型 / 工具。
- CI 自动修复失败超过约定次数。
- 发布阻塞。
- 最终验收。

## Required Labels

优先使用以下标签触发门禁：

```text
needs-owner-decision
needs-product-direction
risk:high
release:blocker
affects:v1.0.0.0
workflow:permission-change
security:sensitive-config
governance:bulk-change
governance:milestone-change
git:delete-branch
budget:exceeded
ai:budget-limit
acceptance:ready
```

## Allowed Behavior

- 可以生成风险摘要。
- 可以生成建议选项。
- 可以回写 GitHub Issue / PR 评论。
- 可以触发企业微信 Owner Gate 通知。

## Forbidden

- 不得绕过 Owner Gate 继续开发。
- 不得自动合并 PR。
- 不得直接推 main。
- 不得自动删除分支。
- 不得自动关闭大量 Issue。
- 不得自行修改产品方向或版本计划。
- 不得在聊天中请求 Owner 直接批准大段实现细节。

## Owner Gate Output

回写 GitHub 时必须包含：

```text
Owner Gate 类型：
触发原因：
影响范围：
建议选项：
是否阻塞继续执行：是
```

聊天只同步状态、对象、下一步。