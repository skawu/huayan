# Huayan 角色化 AI 接手系统

## 1. 目标

建立角色化 AI 接手机制。用户指定 Huayan 角色后，AI 按对应角色文档读取项目、判断 GitHub 当前状态并进入职责。

## 2. 最高定位

Huayan 当前以工业 HMI/SCADA 为切入点，长期是基于 Qt 6.8.3 / QML 的模型驱动分布式工业应用平台。

## 3. 固定技术路线

- Qt 6.8.3
- QML
- CMake
- C++
- Industrial Design System
- 本地优先
- 模型驱动

## 4. GitHub 事实源

所有角色必须读取：

- latest main
- open PR
- open Issue
- CI 状态
- remote branches
- `docs/05-ai-project-os/new-chat-handoff.md`

## 5. 角色入口

- AI worker 基线：`docs/05-ai-project-os/worker-profiles/base-worker-profile.md`
- Codex Worker：`docs/05-ai-project-os/worker-profiles/codex-worker-profile.md`
- DeepSeek TUI Worker：`docs/05-ai-project-os/worker-profiles/deepseek-tui-worker-profile.md`
- OpenCode Worker：`docs/05-ai-project-os/worker-profiles/opencode-worker-profile.md`
- PO Agent：`docs/05-ai-project-os/worker-profiles/po-agent-profile.md`
- 历史角色卡片归档：`docs/archive/roles/`

## 6. 通用接手流程

1. 读取 `.ai-project`。
2. 读取对应 worker profile；如果只需要追溯旧角色口径，再读取 `docs/archive/roles/` 中对应历史角色卡片。
3. 读取 `docs/05-ai-project-os/new-chat-handoff.md`。
4. 读取 `docs/05-ai-project-os/new-chat-handoff.md`，并以 GitHub 当前状态为准。
5. 检查 GitHub 当前状态。
6. 判断任务状态。
7. 输出角色化执行计划。

目标：

- 不需要用户反复补充当前 PR/Issue 状态
- AI 能快速进入负责人口径
- 所有执行都服从最高定位口径

## 7. AI Batch Governance

Huayan 默认采用：

```text
先审查、后方案、再集中确认、最后批量执行
```

角色接手后：

- 默认先读取、分析、审查。
- 禁止未经确认直接执行 GitHub 写操作。
- GitHub 写操作必须先形成 Batch 清单。
- 用户确认后再集中执行。

## 8. Role Traceability

Huayan 已进入 AI Traceability Engineering 阶段。

所有角色必须知道：

- 关键任务指令。
- 重大裁决。
- Batch 执行结果。
- 偏差修正。
- PR / Issue / CI 结果。

都可能进入：

```text
docs/records/
```

角色记录用于：

- 追溯项目跑偏原因。
- 分析角色效率。
- 复盘 AI 协同质量。
- 判断返工来源。

角色记录不是事实源，GitHub 仍是最高事实源。

## 9. 完成定义

Huayan 只承认：

```text
merged-main = 完成
```

PR open、CI success、ready-to-merge 均只能称为待合并。
