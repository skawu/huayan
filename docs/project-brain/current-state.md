# Huayan Project Brain：当前状态

> 版本：V1.1
> 最后更新：2026-05-07

---

## 1. 当前主线状态

| 项目 | 状态 |
|---|---|
| latest main | `cd4d89aa74c0eaecb2ae0d08ecc6a47e69187056` |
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

## 3. V1.1.0.0 当前主 Epic

| Epic | 文档 | 状态 |
|---|---|---|
| DataFlow | `docs/epics/epic-v1.1-dataflow.md` | 主线执行入口 |
| EventFlow | `docs/epics/epic-v1.1-eventflow.md` | 主线执行入口 |
| Industrial UI | `docs/epics/epic-v1.1-industrial-ui.md` | 主线执行入口 |
| CI Governance | `docs/epics/epic-v1.1-ci-governance.md` | 已建立执行规则，持续治理 |

## 4. 已建立基础

- Project Brain 已合入 main。
- Project Operating System 已合入 main。
- New Chat Handoff 已合入 main。
- CI 路径感知已进入主线。
- V1.1.0.0 PRD 已初步建立。
- ActionExecutor / BindingEngine / FlowRuntime 等骨架已作为 V1.1.0.0 实现基础。

## 5. 当前 open PR 裁决状态

| PR | 当前判断 | 处理原则 |
|---|---|---|
| #69 | 已被 #72 覆盖 | 应关闭，不再合并 |
| #70 | Industrial Design System v1 | 需按 Industrial UI / 模型可视化标准重新验收 |
| #57 | Binding / Action Inspector skeleton | 旧骨架 PR，需改为 DataFlow / EventFlow 口径后再继续 |
| #58 | V1.1 architecture boundaries | 基于旧主线的大体量文档 PR，需拆分或重写为 RuntimeGraph / ServiceGraph /模型驱动架构 |
| #59 | Binding editor skeleton | 旧式 BindingEditor PR，需升级为 DataFlow 定义器后再继续 |

## 6. 当前 open Issue 去重方向

| 方向 | 主入口建议 | 重复/待归并 |
|---|---|---|
| DataFlow / Binding UI | #44 | #24 需转为 DataFlow/EventFlow 综合入口或关闭为 superseded |
| Modbus ProtocolAdapter | #42 | #4、#10 需归并到 #42 |
| MQTT ProtocolAdapter | #11 或新建主入口 | #3 与 #11 重复，需保留一个主入口 |
| Industrial Design System | #34 | #1、#6、#8 作为组件子项或归并 |
| V1.0.0.0 启动体验 | #35 | 若 main 已满足启动闭环，应关闭或转 V1.1 Runtime Launcher |
| ProductPipeline headless | #23 | 转为 CI Governance 治理项，不再作为 GUI 发布阻断 |

## 7. 当前关键风险状态

| 风险 | 当前处理 |
|---|---|
| 战略口径双轨 | 已统一为 Qt/QML + 模型驱动，Web 不作为主线 |
| Project Brain 过期 | 本文档作为动态状态入口，需要随重要 PR 更新 |
| Open PR 混乱 | 已建立 PR 裁决表，按 #69/#70/#57/#58/#59 顺序处理 |
| Issue 重复 | 已建立去重方向，后续逐项关闭 duplicate 或改写主入口 |
| V1.1 回退传统 SCADA | 所有 V1.1 PR 必须使用 DataFlow/EventFlow/ProtocolAdapter/AlarmState/TrendService 术语 |
| Merge Gate 缺失 | 新增 `docs/developer/pr-merge-gate.md` |
| 模型与代码骨架断裂 | 新增 RuntimeGraph 最小闭环建议 |
| UI 退化为组件库 | Industrial UI 必须表达模型对象 |
| V1.0 遗留污染 V1.1 | #23/#35 转治理或关闭 |
| Owner 制未落地 | 新增 PR Owner 模板 |

## 8. 新执行者接手原则

新聊天窗口、新 AI、新执行者必须先读：

1. `docs/developer/new-chat-handoff.md`
2. `docs/project-brain/current-state.md`
3. `docs/developer/pr-merge-gate.md`
4. 当前任务关联 Epic
5. 当前 open PR / open Issue 实时状态

不得只依赖历史聊天记忆。