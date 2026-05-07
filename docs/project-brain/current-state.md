# Huayan Project Brain：当前状态

> 版本：V1.2
> 最后更新：2026-05-07

---

## 1. 当前主线状态

| 项目 | 状态 |
|---|---|
| latest main | `99a186279350007ac3f0b692fad4d17ab6be4374` |
| 当前开发版本 | V1.1.0.0 |
| 上一个基础版本 | V1.0.0.0 |
| 当前项目系统 | Project Brain + Project Operating System + AI Engineering Automation 已进入主线 |
| 当前主线方向 | 模型驱动分布式工业应用平台 |

## 2. 最高定位口径

Huayan 当前以工业 HMI/SCADA 为切入点，但长期定位不是普通 SCADA，而是：

**基于 Qt 6.8.3 / QML 的模型驱动分布式工业应用平台。**

执行层必须据此理解当前工作：

- SCADA 页面、监控界面、告警界面只是入口形态
- Designer / Runtime / Metadata / ProjectDocument / DataFlow / EventFlow 才是主平台能力
- 不允许把项目再次收窄成“页面项目”或“面板项目”

## 3. 固定技术路线

- Qt 6.8.3
- QML
- CMake
- Qt 风格
- Industrial Design System
- 本地优先
- 模型驱动

明确不做：

- 不做 Web 重构
- 不偏离 Qt 技术路线
- 不让 QML 组件直接连接真实协议
- 不用传统 SCADA 功能堆砌替代模型驱动路线

## 4. AI Engineering Automation

| 模块 | 状态 |
|---|---|
| project-state-sync workflow | 建设中 |
| Sync-ProjectState.ps1 | 建设中 |
| GitHub-as-source-of-truth | 已建立 |
| PR Batch Review Template | 已建立 |
| AI handoff automation | 建设中 |

自动化目标：

- 新 AI 可快速接手
- GitHub 成为事实源
- current-state.md 可由脚本辅助更新
- PR Batch Review 使用固定模板

## 5. V1.1.0.0 当前主 Epic

| Epic | 文档 | 状态 |
|---|---|---|
| DataFlow | `docs/epics/epic-v1.1-dataflow.md` | 主线执行入口 |
| EventFlow | `docs/epics/epic-v1.1-eventflow.md` | 主线执行入口 |
| Industrial UI | `docs/epics/epic-v1.1-industrial-ui.md` | 主线执行入口 |
| CI Governance | `docs/epics/epic-v1.1-ci-governance.md` | 已建立执行规则，持续治理 |

## 6. 当前执行约束

任何 AI / 执行者不得将 Huayan 定义为：

- SCADA 页面项目
- 监控面板项目
- 仅靠页面样机推进的前端工程

统一解释必须是：

**Huayan 当前用工业 HMI/SCADA 场景切入，但主线目标是模型驱动分布式工业应用平台。**

## 7. 新执行者接手原则

新聊天窗口、新 AI、新执行者必须先读：

1. `docs/developer/new-chat-handoff.md`
2. `docs/developer/ai-engineering-automation.md`
3. `docs/project-brain/current-state.md`
4. `docs/developer/pr-merge-gate.md`
5. 当前任务关联 Epic
6. 当前 open PR / open Issue 实时状态

不得只依赖历史聊天记忆。
