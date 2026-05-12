# Huayan ????

> Status: canonical  
> Source: `docs/project-brain/current-state.md`  
> Sync rule: GitHub latest main / open PR / open Issue / CI is the operational source.  

# Huayan Project Brain：当前状态

> 版本：V1.3  
> 最后更新：2026-05-12

---

## 1. 当前主线状态

| 项目 | 状态 |
|---|---|
| latest main | 以 GitHub `main` 实时状态为准 |
| 当前开发版本 | V1.1.0.0 |
| 上一个基础版本 | V1.0.0.0 |
| 当前项目系统 | Project Brain + Project Operating System + AI Engineering Automation 已进入主线 |
| 当前主线方向 | 模型驱动分布式工业应用平台 |
| 最近一次治理专项审计 | AI 大项目开发管理治理专项审计，已通过 #97 / #98 进入归档流程 |

## 2. 最新关键状态

V1.1.0.0 第一阶段模型驱动 DataFlow 真闭环已经进入主线：

```text
ProjectDocument → BindingModel → BindingEngine → RuntimeDataBridge → StaticTagService → UI Property
```

该闭环意味着 Huayan 已经从 V1.0.0.0 的基础展示框架，进入 V1.1.0.0 的模型驱动 Runtime 内核建设阶段。

当前治理重点已转为：

1. Designer Binding / Action 编辑闭环。
2. EventFlow 最小运行链。
3. ProtocolAdapter / Modbus TCP 只读点位接入。
4. AlarmState / TrendService 最小服务。
5. current-state 同步、分支清理、Issue 去重、审计归档等 AI 大项目治理闭环。

## 3. 最高定位口径

Huayan 当前以工业 HMI/SCADA 为切入点，但长期定位不是普通 SCADA，而是：

**基于 Qt 6.8.3 / QML 的模型驱动分布式工业应用平台。**

执行层必须据此理解当前工作：

- SCADA 页面、监控界面、告警界面只是入口形态
- Designer / Runtime / Metadata / ProjectDocument / DataFlow / EventFlow 才是主平台能力
- 不允许把项目再次收窄成“页面项目”或“面板项目”

## 4. 固定技术路线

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

## 5. AI Engineering Automation

| 模块 | 状态 |
|---|---|
| project-state-sync workflow | 建设中 |
| Sync-ProjectState.ps1 | 建设中 |
| GitHub-as-source-of-truth | 已建立 |
| PR Batch Review Template | 已建立 |
| AI handoff automation | 建设中 |
| 审计归档机制 | 建设中，归档目录为 `docs/project-brain/audits/` |
| GitHub 写操作集中确认机制 | 已纳入治理要求，需后续继续固化 |

自动化目标：

- 新 AI 可快速接手
- GitHub 成为事实源
- current-state.md 可由脚本辅助更新
- PR Batch Review 使用固定模板
- 重大审计结论可从 docs 追溯

## 6. V1.1.0.0 当前主 Epic

| Epic | 文档 | 状态 |
|---|---|---|
| DataFlow | `docs/epics/epic-v1.1-dataflow.md` | Runtime 真闭环已进入主线，Designer 编辑闭环待推进 |
| EventFlow | `docs/epics/epic-v1.1-eventflow.md` | 主线执行入口，需补齐 Action UI / ActionModel 编辑链 |
| Industrial UI | `docs/epics/epic-v1.1-industrial-ui.md` | 主线执行入口，需避免纯视觉资产与真实 Runtime 状态脱节 |
| CI Governance | `docs/epics/epic-v1.1-ci-governance.md` | 已建立执行规则，持续治理 |
| ProtocolAdapter | 关联 Modbus / MQTT 需求 | 需推进 Modbus TCP 只读最小闭环 |
| AlarmState / TrendService | 关联 V1.1 工业能力 | 需推进最小服务与 Runtime 展示闭环 |

## 7. AI 大项目治理当前重点

近期治理优先级：

1. 所有重大审计报告必须归档到 `docs/project-brain/audits/`。
2. 重大治理结论不得只停留在聊天记录中。
3. 每次重大 PR 合并后，如影响主线状态，必须同步更新本文件。
4. 新 AI / 新聊天接手时，不仅要读取 handoff 文档，还必须输出“接手校验报告”。
5. PR 模板需逐步补充 AI 执行字段，包括执行角色、是否 AI 生成、是否经用户确认写入 GitHub。
6. 每次阶段性推进后，应执行 Branch Lifecycle Review，清理已合并或过期分支。
7. Issue 需要定期做去重与过期检查，避免 AI 重复执行。
8. ChatGPT / AI 涉及 GitHub 写操作时，必须先形成操作清单，经用户一次性确认后集中执行。

## 8. 当前执行约束

任何 AI / 执行者不得将 Huayan 定义为：

- SCADA 页面项目
- 监控面板项目
- 仅靠页面样机推进的前端工程

统一解释必须是：

**Huayan 当前用工业 HMI/SCADA 场景切入，但主线目标是模型驱动分布式工业应用平台。**

## 9. 新执行者接手原则

新聊天窗口、新 AI、新执行者必须先读：

1. `docs/developer/new-chat-handoff.md`
2. `docs/developer/ai-engineering-automation.md`
3. `docs/project-brain/current-state.md`
4. `docs/developer/pr-merge-gate.md`
5. `docs/project-brain/audits/README.md`
6. 当前任务关联 Epic
7. 当前 open PR / open Issue 实时状态

不得只依赖历史聊天记忆。

如果发现本文件与 GitHub 当前状态不一致，应优先报告差异，并以 GitHub 当前事实为准。
