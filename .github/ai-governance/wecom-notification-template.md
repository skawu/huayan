# Huayan Owner Gate 企业微信通知模板

```text
【Huayan｜{notification_title}】

项目名：Huayan
通知类型：{notification_title}
对象：{target_type} #{target_number}
标题：{title}
当前标签：{labels}
触发原因：{gate_reason}

AI 判断摘要：
{ai_summary}

建议负责人处理方式：
1. 同意继续
2. 要求返工
3. 调整范围
4. 暂停任务
5. 转人工处理

可复制 GitHub 指令模板（请在对应 Issue / PR 评论区回复）：
/approve      同意继续
/rework       要求返工
/pause        暂停任务
/scope-change 调整范围
/human        转人工处理

GitHub 处理入口：
{target_url}
```

示例：

```text
【Huayan｜需要负责人决策】

项目名：Huayan
通知类型：产品方向确认
对象：Issue #123
标题：V1.1.0.0 绑定编辑器交互方案确认
当前标签：needs-product-direction, product:decision
触发原因：该任务影响 Designer Inspector 主交互路径，需要负责人确认后 AI 才能继续推进。

AI 判断摘要：
该任务影响 Huayan 产品方向或关键交互路径，普通 AI 静默自治不应继续越权推进。

建议负责人处理方式：
1. 同意继续
2. 要求返工
3. 调整范围
4. 暂停任务
5. 转人工处理

可复制 GitHub 指令模板（请在对应 Issue / PR 评论区回复）：
/approve      同意继续
/rework       要求返工
/pause        暂停任务
/scope-change 调整范围
/human        转人工处理

GitHub 处理入口：
https://github.com/skawu/huayan/issues/123
```
