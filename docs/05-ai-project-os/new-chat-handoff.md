# Huayan 新 AI 接手手册

> Status: canonical

新 AI / 新聊天接手 Huayan 时，必须以 GitHub 当前状态为事实源，不得只依赖聊天记忆。

## 最小读取入口

1. `docs/00-project/project-positioning.md`
2. `docs/00-project/project-constitution.md`
3. `docs/00-project/current-state.md`
4. `docs/05-ai-project-os/new-chat-handoff.md`
5. `docs/04-development/pr-merge-gate.md`
6. 当前任务关联的 `docs/06-epics/*.md`
7. GitHub open PR / open Issue / CI / latest main

## 接手流程

1. 读取 canonical 文档。
2. 检查 GitHub open PR、open Issue、CI 和 latest main。
3. 判断任务是否已经进入 GitHub Issue 任务池。
4. 判断当前任务状态。
5. 检查是否存在 P0 阻断。
6. 输出接手校验报告。
7. 再建立执行计划。

## 完成定义

Huayan 只承认：`merged-main = 完成`。

PR open、CI success、ready-to-merge、分支已提交都不能称为完成。

## 写操作规则

ChatGPT / AI 涉及 GitHub 写操作时，必须先形成操作清单。用户确认后，才能集中执行。

## P0 阻断处理

如果存在 P0 阻断，例如文档乱码、CI 阻断、构建失败、主线状态不一致，应优先处理 P0 阻断，不得继续扩大功能范围。
