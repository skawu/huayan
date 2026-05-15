# Huayan 当前状态

> Status: historical-reference  
> Last updated: 2026-05-13  
> GitHub 实时状态优先声明：本文档仅作历史参考，不作为最高事实源。  
> 如果本文档与 GitHub 当前 latest `main`、open PR、open Issue 或 CI 状态不一致，**必须以 GitHub 实时状态为准**。  
> AI Agent 接手时不得仅依赖本文档判断 P0 阻断、任务进度或分支状态。

## 1. 当前主线状态

| 项目 | 状态 |
| --- | --- |
| 当前主线 | GitHub `main` |
| 当前开发版本 | V1.1.0.0 |
| 上一个基础版本 | V1.0.0.0 |
| 项目定位 | 基于 Qt 6.8.3 / QML 的模型驱动分布式工业应用平台 |
| 完成口径 | merged-main 才算完成 |
| 当前 P0 阻断 | #111 AI 协作执行偏差、文档乱码与任务未入池专项审计 |
| #110 状态 | 已暂停，等待 #111 审计与修复完成后重新评估 |

## 2. P0 编码/乱码专项状态

2026-05-13，用户在 GitHub 查看文档时发现新文档存在中文乱码。核查确认：部分文档内容已经被写入为连续问号乱码占位符，不是浏览器显示问题。

当前处理原则：

1. 暂停 #110 合并推进。
2. 以 #111 作为任务池事实源执行审计与修复。
3. 修复所有已识别乱码 Markdown 文件。
4. 增加文本编码和高密度问号检查，防止回归。
5. 修复完成前不得声明 AI Project OS 批次完成。

## 3. 当前主线重点

V1.1.0.0 仍以模型驱动 Runtime 内核为主线：

```text
ProjectDocument → BindingModel → BindingEngine → RuntimeDataBridge → StaticTagService → UI Property
```

后续重点：

1. Designer Binding / Action 编辑闭环。
2. EventFlow 最小运行链。
3. ProtocolAdapter / Modbus TCP 只读点位接入。
4. AlarmState / TrendService 最小服务。
5. AI 大项目治理闭环，包括状态同步、审计归档、分支清理、Issue 去重和编码检查。

## 4. 最高定位口径

Huayan 当前以工业 HMI/SCADA 为切入点，但长期定位不是普通 SCADA，而是基于 Qt 6.8.3 / QML 的模型驱动分布式工业应用平台。

执行层必须据此理解当前工作：

- SCADA 页面、监控界面、告警界面只是入口形态。
- Designer / Runtime / Metadata / ProjectDocument / DataFlow / EventFlow 是平台主能力。
- 不允许把项目再次收窄成页面项目、面板项目或普通后台项目。

## 5. 固定技术路线

- Qt 6.8.3
- QML
- CMake
- C++
- Runtime First
- Industrial Design System
- 本地优先
- 模型驱动
- GitHub 是事实源

明确不做：

- 不做 Web 重构。
- 不偏离 Qt 技术路线。
- 不让 QML 组件直接连接真实协议。
- 不用传统功能堆砌替代模型驱动路线。

## 6. 新执行者接手原则

新聊天窗口、新 AI、新执行者必须先读：

1. `docs/00-project/project-positioning.md`
2. `docs/00-project/project-constitution.md`
3. `docs/00-project/current-state.md`
4. `docs/05-ai-project-os/new-chat-handoff.md`
5. `docs/04-development/pr-merge-gate.md`
6. 当前任务关联 Epic
7. 当前 open PR / open Issue / CI / latest main

不得只依赖历史聊天记忆。如果发现本文档与 GitHub 当前状态不一致，应以 GitHub 当前事实为准，并先报告差异。
