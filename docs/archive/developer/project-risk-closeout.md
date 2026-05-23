# Huayan 项目风险收口与裁决表

> 目标：消除当前项目管理、战略、PR、Issue 与模型驱动落地中的 10 个关键风险。  
> 适用版本：V1.1.0.0 起。

## 1. 风险收口总览

| 编号 | 风险 | 收口动作 | 状态 |
|---|---|---|---|
| R1 | 战略口径双轨 | 更新 Project Brain vision，统一为 Qt/QML + 模型驱动，不做 Web 重构 | 已处理 |
| R2 | Project Brain 状态过期 | 更新 current-state，明确最新 main、open PR 裁决、Issue 去重方向 | 已处理 |
| R3 | Open PR 混乱 | 建立 PR 裁决表；#69 关闭；#57/#58/#59/#70 给出处理原则 | 执行中 |
| R4 | Issue 重复 | 建立 Issue 去重表，后续按主入口关闭 duplicate | 执行中 |
| R5 | V1.1 回退传统 SCADA | Merge Gate 强制 DataFlow/EventFlow/ProtocolAdapter/AlarmState/TrendService 术语 | 已处理 |
| R6 | 缺少 Merge Gate | 新增 `docs/04-development/pr-merge-gate.md` | 已处理 |
| R7 | 模型与代码骨架断裂 | 技术基线新增 RuntimeGraph 最小要求 | 已处理 |
| R8 | UI 变成普通组件库 | Industrial UI PR 必须表达模型对象，不只是控件 | 已处理 |
| R9 | V1.0 遗留污染 V1.1 | #23 转 CI Governance；#35 按 Runtime Launcher 或关闭处理 | 执行中 |
| R10 | Owner 机制未落地 | Merge Gate 新增 PR Owner 模板 | 已处理 |

## 2. Open PR 裁决

| PR | 标题 | 当前状态 | 裁决 |
|---|---|---|---|
| #69 | docs: add V1.1 project governance rules | 与 #72 已合并内容重复 | 关闭，不合并 |
| #70 | Industrial Design System v1 | mergeable=false，需重审 | 保留 open，但必须按 Industrial UI / 模型可视化标准重审 |
| #57 | Binding and Action inspector skeleton | 基于旧 main，术语偏旧 | 不直接合并，要求重写为 DataFlow / EventFlow Skeleton |
| #58 | V1.1 architecture boundaries | 体量大，基于旧主线 | 不直接合并，拆分为 RuntimeGraph / ServiceGraph / model docs |
| #59 | Binding editor skeleton | 基于旧 main，偏配置面板 | 不直接合并，升级为 DataFlow 定义器后再继续 |

## 3. Open Issue 去重策略

### 3.1 DataFlow / EventFlow

- 主入口：#44 Designer Binding UI。
- #24 可作为 DataFlow + EventFlow 综合背景，但必须改写模型驱动术语；否则关闭为 superseded。

### 3.2 Modbus / MQTT

- Modbus 主入口：#42。
- #4、#10 关闭为 duplicate 或保留为历史背景，不再作为执行入口。
- MQTT 主入口：#11。
- #3 关闭为 duplicate 或保留为历史背景，不再作为执行入口。

### 3.3 Industrial UI

- 主入口：#34。
- #1、#6、#8 作为子项或后续细分，不作为当前顶层方向。

### 3.4 V1.0.0.0 遗留

- #23：降级为 CI/headless 治理项，归入 CI Governance，不阻断 GUI 发布体验。
- #35：如果 V1.0.0.0 Runtime 启动闭环已满足，应关闭；若需继续，则拆为 V1.1.0.0 Runtime Launcher / Recent Project。

## 4. V1.1.0.0 唯一执行池

V1.1.0.0 只允许从以下 Epic 进入执行：

| Epic | 模型对象 | 文档 |
|---|---|---|
| DataFlow | Binding UI / BindingEngine | `docs/epics/epic-v1.1-dataflow.md` |
| EventFlow | Action UI / ActionExecutor | `docs/epics/epic-v1.1-eventflow.md` |
| Industrial UI | Industrial Design System | `docs/epics/epic-v1.1-industrial-ui.md` |
| CI Governance | CI / GUI 验收 / Project Operating System | `docs/epics/epic-v1.1-ci-governance.md` |

ProtocolAdapter、AlarmState、TrendService 必须挂靠 DataFlow / RuntimeGraph / ServiceGraph 路线推进，不能单独变成传统功能清单。

## 5. 合并顺序建议

1. 合并本风险收口 PR。
2. 关闭 #69。
3. 审查 #70：若符合 Industrial UI / 模型可视化标准，则 rebase 后继续；否则 request changes。
4. 处理 #57/#59：如果继续做，必须重写为 DataFlow/EventFlow Skeleton。
5. 处理 #58：拆分为 RuntimeGraph / ServiceGraph 文档，不直接合并大体量旧文档。
6. 逐步清理 Issue duplicate。

## 6. 禁止事项

- 不允许再创建传统“功能堆砌”式 V1.1.0.0 Backlog。
- 不允许直接合并旧 PR 覆盖 Project Brain / Project Operating System。
- 不允许把 Web 组态作为主线。
- 不允许把 Binding UI 做成普通属性表单。
- 不允许把 Action UI 做成按钮行为配置。
- 不允许让 QML 直接连接 Modbus/MQTT。
- 不允许把 AlarmService 做成静态告警表。
- 不允许 CI 未完成时声明 success。
