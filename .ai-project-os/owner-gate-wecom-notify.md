# Owner Gate 企业微信通知

## 概述

Owner Gate 触发时，向企业微信群发送通知，提醒 Project Owner 复核。

## 配置步骤

### 1. 获取企业微信 Webhook

1. 在企业微信群中添加群机器人。
2. 复制 Webhook 地址（格式：`https://qyapi.weixin.qq.com/cgi-bin/webhook/send?key=...`）。

### 2. 设置 GitHub Secret

在仓库 Settings → Secrets and variables → Actions 中添加：

| Secret | 说明 |
|--------|------|
| `WECOM_OWNER_GATE_WEBHOOK` | 企业微信机器人 Webhook URL（首选） |
| `WECHAT_WORK_BOT_WEBHOOK` | 兼容后备（同上） |
| `WECOM_WEBHOOK_URL` | 兼容后备（同上） |
| `WECOM_MENTION_MOBILE` | 可选：@某人手机号 |

### 3. 测试通知

执行 workflow_dispatch：

```bash
gh workflow run owner-gate-wecom-notify.yml \
  --repo skawu/huayan \
  --field target_type=issue \
  --field target_number=1 \
  --field reason="测试通知"
```

## 本地 Dry-run

不需要 Secret 即可测试消息渲染：

```bash
echo '这是一条测试通知' > /tmp/test_msg.md
python scripts/ai/send_wecom_notification.py \
  --message-file /tmp/test_msg.md \
  --dry-run
```

## 通知触发条件

- Issue/PR 被标记 `needs-owner-decision`、`needs-owner-review` 等标签
- PR 标记 `ready_for_review`
- 手动 workflow_dispatch

## 安全说明

- Webhook URL 属于敏感信息，必须通过 GitHub Secret 注入。
- 脚本和 workflow 不会在日志中打印 Webhook URL。
- Webhook 缺失时 workflow 会以 exit code 2 退出并输出可读错误。
