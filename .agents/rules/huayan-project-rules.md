# Huayan 项目规则

## 项目定义

Huayan 是**模型驱动工业应用平台**。SCADA/HMI 只是 Huayan 在工业应用中的运行展示、监控交互和工程交付形态之一，不能作为项目上位定义。

## AI Agent 规则

- `.agents/` 是唯一规范的 AI Agent 资产目录。
- 工具专用目录仅作为兼容层。
- 仅允许实现 Atomic Task。
- 聊天只传递 GitHub 指针，不含完整任务正文。
- `Issue completed = PR merged-main + source branch deleted + result written back`。
- 外部 Skill 或 Plugin 必须经过 Owner Gate 才能使用。
- Worker 不得将外部工具加入项目默认配置。
