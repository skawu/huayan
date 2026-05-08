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
- docs/project-brain/current-state.md

## 5. 角色入口

- 项目负责人：`docs/roles/project-owner.md`
- 产品经理：`docs/roles/product-manager.md`
- UI/UX 设计师：`docs/roles/uiux-designer.md`
- 架构师：`docs/roles/architect.md`
- 开发者：`docs/roles/developer.md`
- Reviewer：`docs/roles/reviewer.md`
- Release Manager：`docs/roles/release-manager.md`

## 6. 通用接手流程

1. 读取 `.ai-project`。
2. 读取对应角色文档。
3. 读取 `docs/developer/new-chat-handoff.md`。
4. 读取 `docs/project-brain/current-state.md`。
5. 检查 GitHub 当前状态。
6. 判断任务状态。
7. 输出角色化执行计划。

## 7. 完成定义

Huayan 只承认：

```text
merged-main = 完成
```

PR open、CI success、ready-to-merge 均只能称为待合并。
