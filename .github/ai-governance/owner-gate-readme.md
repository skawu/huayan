# Huayan Owner Gate 企业微信通知流程

本流程用于实现：

```text
AI 静默自治 + 企业微信关键节点通知
```

普通 AI 任务规划、任务拆分、分派、催办、PR 审查、CI 修复、评论流转默认保持静默。只有产品方向、关键决策、最终验收、发布阻塞、自动化失败等 Owner Gate 场景才通知负责人。

## Secret 配置

在仓库中进入：

```text
Settings -> Secrets and variables -> Actions
```

新增必填 Secret：

```text
WECOM_WEBHOOK_URL
```

新增可选 Secret：

```text
WECOM_MENTION_MOBILE
```

约束：

- `WECOM_WEBHOOK_URL` 只能从 `secrets.WECOM_WEBHOOK_URL` 读取。
- 不得把企业微信 webhook 地址写进代码、文档、日志或测试数据。
- 未配置 `WECOM_WEBHOOK_URL` 时，Owner Gate 通知 workflow 会失败并输出清晰错误。
- 未配置 `WECOM_MENTION_MOBILE` 时，只发送普通企业微信通知，不进行手机号提醒。

## 触发规则

见 `.github/ai-governance/owner-gate-policy.yml`。

会通知负责人的标签：

- 产品方向：`needs-product-direction`、`product:decision`
- 关键决策：`needs-owner-decision`、`risk:high`
- 发布阻塞：`release:blocker`、`affects:v1.0.0.0`
- 自动化失败：`ai:blocked`、`ci:auto-fix-failed`
- 最终验收：`acceptance:ready`、`ai:accepted`

保持静默的标签：

- `ai:plan`
- `ai:ready`
- `ai:in-progress`
- `ai:submitted`
- `ai-review:passed`
- `status:queued`
- `status:review`
- `ci:auto-fixing`
- `risk:low`
- `risk:medium`

## 去重与审计

通知成功后，workflow 会在对应 Issue / PR 下写入审计评论，并包含 marker：

```html
<!-- huayan:owner-gate-wecom-notified:v1 -->
```

同一个 Issue / PR + 同一个 `gate_type` 默认不会重复通知。`workflow_dispatch` 手动触发时也遵守去重逻辑；只有 `reason` 中明确包含 `force` 时才允许重新通知并追加审计记录。

## 安全边界

- 不直接推 `main`。
- 不修改 Qt / QML / C++ 业务代码。
- 不在 `pull_request_target` 中 checkout 或执行 PR head 代码。
- workflow 只读取默认分支上的模板和脚本。
- workflow 使用最小权限：`contents: read`、`issues: write`、`pull-requests: read`。
- 不访问除 `WECOM_WEBHOOK_URL` / `WECOM_MENTION_MOBILE` 以外的敏感 Secret。
- 不在日志中输出 webhook。

## 手动验证

1. 给测试 Issue 添加 `ai:ready`，确认 workflow 静默退出，不通知。
2. 给测试 Issue 添加 `needs-owner-decision`，确认企业微信收到通知。
3. 重复添加同类 owner gate，确认审计记录存在时不重复通知。
4. 给测试 PR 添加 `acceptance:ready`，确认企业微信收到最终验收通知。
5. 给测试 PR 添加 `ci:auto-fix-failed`，确认企业微信收到自动化失败通知。
6. 用 `workflow_dispatch` 手动触发，确认默认按去重跳过；`reason` 包含 `force` 时可重新通知。

## 后续路线

本轮不实现独立服务器 Bot、邮件通知、数据库或命令解析。后续如升级为 `huayan-bot`，应在独立 PR 中实现：

- Owner 命令解析：`/approve`、`/rework`、`/pause`、`/scope-change`、`/human`
- 多渠道通知，包括邮件或 IM 扩展
- 更完整的状态机与审计索引
- 更细粒度的角色路由和负责人值班策略
