# Huayan Project Brain：当前状态

> 版本：V1.1
> 最后更新：2026-05-07

---

## 1. 当前主线状态

| 项目 | 状态 |
|---|---|
| latest main | `5b52d96f2f04bbb6e062f95f434e49abea736af7` |
| 当前开发版本 | V1.1.0.0 |
| 上一个基础版本 | V1.0.0.0 |
| 当前项目系统 | Project Brain + Project Operating System 已合入 main |
| 当前主线方向 | 模型驱动的分布式工业应用平台 |

## 2. 固定技术路线

- Qt 6.8.3。
- QML。
- CMake。
- Qt 风格。
- Industrial Design System。
- 本地优先。
- 模型驱动。

明确不做：

- 不做 Web 重构。
- 不偏离 Qt 技术路线。
- 不让 QML 组件直接连接真实协议。
- 不用传统 SCADA 功能堆砌替代模型驱动路线。

## 3. AI Engineering Automation

| 模块 | 状态 |
|---|---|
| project-state-sync workflow | 建立中 |
| Sync-ProjectState.ps1 | 建立中 |
| GitHub-as-source-of-truth | 已建立 |
| PR Batch Review Template | 已建立 |
| AI handoff automation | 建立中 |

自动化目标：

- 新 AI 可快速接手。
- GitHub 成为事实源。
- current-state.md 可由脚本辅助更新。
- PR Batch Review 使用固定模板。

## 4. AI Engineering Automation Roadmap

### V1 可用级（当前 PR #74）

- PR / Issue / CI / Epic / Branch 状态汇总。
- PR Batch Review 固定格式。
- Branch Lifecycle Summary。
- new-chat-handoff 接手入口。

### V2 增强级（后续）

等 V1 运行稳定后启动，不在当前 PR 中实现。

V2 范围：

- 自动更新 current-state.md。
- 自动生成 Issue 去重建议。
- 自动生成 Epic 进度。
- 自动生成 PR Review 建议。

### V3 高自动化级（长期）

- 自动关闭 Issue。
- 自动删除分支。
- 自动打 label。
- 自动创建 Issue。
- 自动合并 PR。

V2 / V3 是后续路线，不得遗忘；但当前 V1.1.0.0 主线优先恢复产品开发。

## 5. V1.1.0.0 当前主 Epic

| Epic | 文档 | 状态 |
|---|---|---|
| DataFlow | `docs/epics/epic-v1.1-dataflow.md` | 主线执行入口 |
| EventFlow | `docs/epics/epic-v1.1-eventflow.md` | 主线执行入口 |
| Industrial UI | `docs/epics/epic-v1.1-industrial-ui.md` | 主线执行入口 |
| CI Governance | `docs/epics/epic-v1.1-ci-governance.md` | 已建立执行规则，持续治理 |

## 6. 新执行者接手原则

新聊天窗口、新 AI、新执行者必须先读：

1. `docs/developer/new-chat-handoff.md`
2. `docs/developer/ai-engineering-automation.md`
3. `docs/project-brain/current-state.md`
4. `docs/developer/pr-merge-gate.md`
5. 当前任务关联 Epic
6. 当前 open PR / open Issue 实时状态

不得只依赖历史聊天记忆。
