# Huayan 项目规则

## 项目定义

Huayan 是**模型驱动工业应用平台**。SCADA/HMI 只是 Huayan 在工业应用中的运行展示、监控交互和工程交付形态之一，不能作为项目上位定义。

## AI Agent 规则

- `.agents/` 是唯一的事实源 AI Agent 资产目录。
- 工具专属目录（`.opencode/`、`.claude/`）仅为兼容层，不可作为独立事实源。
- 只有 Atomic Task 可以直接实现。
- 聊天仅传递 GitHub 指针，不传递完整任务正文。
- `Issue completed = PR merged-main + source branch deleted + result written back`。
- 外部 Skill/Plugin 使用前必须 Owner Gate 审批。
- Worker 不得将外部工具加入项目默认配置。
