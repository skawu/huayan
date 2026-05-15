# Huayan AI Project OS

Huayan AI Project OS 是 Huayan 项目的智能协作开发规范入口。

## 文档层级

1. `AGENTS.md`：统一接手入口。
2. `docs/05-ai-project-os/README.md`：流程规范说明。
3. `docs/05-ai-project-os/ai-project-os.md`：执行规则正文。
4. `docs/05-ai-project-os/new-chat-handoff.md`：当前状态交接。
5. `docs/04-development/agent-runtime-profiles.md`：Agent Runtime Profile。
6. GitHub Issue / PR：具体任务事实源。

## 基本流程

初始化 → 读取 Issue → 回写计划 → 创建分支 → 修改与验证 → 创建 PR → 合入 main → 源分支收口 → 回写完成状态。

## 完成口径

`Issue completed = PR merged-main + source branch deleted or keep reason written`

## Profile 结构

统一流程规范适用于所有智能体。具体工具的安装、启动、模型、成本和操作差异由 Agent Runtime Profile 说明。
