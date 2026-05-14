# Final Acceptance Notification Template

用于 Owner Gate 最终验收通知。AI / Worker 在触发 `acceptance:ready` 或 `ai:accepted` 时，应确保通知内容至少包含以下字段。

```text
【Huayan｜最终验收】

关联 Issue：

PR 链接：

变更摘要：

测试结果：

AI Review 结论：

CI 状态：

风险与回滚：

是否建议合并：

是否影响 V1.0.0.0：

GitHub 链接：
```

验收通知只用于最终 Owner Gate，不用于普通 AI Review、PR 评论流转或 CI 自动修复过程。
