# Huayan 当前状态

> Status: canonical  
> Last updated: 2026-05-13
> Sync rule: GitHub latest `main`, open PR, open Issue, and CI are the operational source of truth.

## 1. 当前主线状态

| 项目 | 状态 |
| --- | --- |
| 当前主线 | GitHub `main` |
| 当前开发版本 | V1.1.0.0 |
| 项目定位 | 基于 Qt 6.8.3 / QML 的模型驱动分布式工业应用平台 |
| 当前治理阶段 | 文档治理与 AI Project OS V1 骨架已进入 `main` |
| 完成口径 | merged-main 才算完成 |

## 2. AI Project OS 批次状态

2026-05-13，以下 8 个治理 PR 已按顺序 merged-main：

| 顺序 | PR | 内容 |
| --- | ---: | --- |
| 1 | #102 | 文档治理方案与目录设计 |
| 2 | #103 | 文档盘点清单 |
| 3 | #104 | 新目录骨架与 canonical 文档迁移 |
| 4 | #106 | 旧文档归档与接手规则更新 |
| 5 | #105 | AI Project OS 设计文档 |
| 6 | #107 | AI Project OS schema |
| 7 | #108 | AI Project OS tools |
| 8 | #109 | AI Project OS GitHub Actions |

本批次完成后，Huayan 已具备以下治理基线：

- 文档治理基线已建立。
- `docs/00-project/` canonical 文档入口已建立。
- 新 AI handoff 入口已建立：`docs/05-ai-project-os/new-chat-handoff.md`。
- AI Project OS 设计、schema、tools、workflow 骨架已建立。
- Workflow 保持 dry-run / check-only，不执行自动合并、删除分支、关闭 Issue 或直接写 main。

## 3. 当前 canonical 入口

新 AI 接手项目时，最小读取入口为：

1. `docs/00-project/project-positioning.md`
2. `docs/00-project/project-constitution.md`
3. `docs/00-project/current-state.md`
4. `docs/05-ai-project-os/new-chat-handoff.md`
5. `docs/04-development/pr-merge-gate.md`
6. 当前任务关联 `docs/06-epics/*.md`
7. GitHub open PR / open Issue / CI / latest main

## 4. 固定技术路线

Huayan 当前以工业 HMI/SCADA 为切入点，但长期定位不是普通 SCADA，而是基于 Qt 6.8.3 / QML 的模型驱动分布式工业应用平台。

必须坚持：

- Qt 6.8.3
- QML
- CMake
- C++
- Runtime First
- 模型驱动
- Industrial Design System
- 工业可信度
- 煤矿优先
- GitHub 是事实源
- merged-main 才算完成

不得把 Huayan 简化为：

- SCADA 页面项目
- 监控面板项目
- 工业大屏项目
- Web 后台项目
- 控件堆叠式 QML Demo

## 5. 下一阶段

下一阶段进入 AI Project OS dry-run 验证，而不是继续扩大文档数量。

优先验证：

- baseline snapshot dry-run
- PR classification dry-run
- merge gate report dry-run
- action plan 生成与人工确认流程
- current-state sync dry-run
- audit record 写入流程

真实 GitHub 写操作仍必须由用户确认，不得由 AI 绕过 Action Plan 执行。
