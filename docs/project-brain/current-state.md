# Huayan Project Brain：当前状态

更新时间：V1.1.0.0 规划与早期实现阶段

## 1. 已确认定位

- V1.0.0.0：开源 SCADA 基础框架与体验版。
- V1.1.0.0：模型驱动最小闭环。
- 长期定位：模型驱动的分布式工业应用平台。

## 2. 已固化技术基线

- Qt 6.8.3。
- QML。
- CMake。
- Qt 风格工业设计系统。
- 不做 Web 重构。
- 不偏离 Qt 技术路线。

## 3. 已形成的核心方向

| 方向 | 当前状态 |
|---|---|
| DataFlow | Binding UI 已转向数据流可视化表达 |
| EventFlow | ActionExecutor 骨架已进入主线，Action UI 应按事件链推进 |
| ProtocolAdapter | Modbus TCP / MQTT 应作为数据源节点，而不是协议直连 UI |
| AlarmState | AlarmService 应作为规则驱动状态机，而不是告警列表 |
| TrendService | 应作为数据流观察节点和时间序列服务推进 |
| RuntimeGraph | V1.2.0.0 重点增强方向 |
| Industrial Design System | V1.1.0.0 设计稿已要求数据流、事件链、状态机表达 |

## 4. 近期已合并方向

- V1.1.0.0 PRD 第一批已合并。
- ActionExecutor 最小骨架已合并。
- Binding UI 已升级为 DataFlow 可视化方向。
- CI 已加入路径感知优化，docs-only PR 可走文档检查。
- V1.1.0.0 高保真设计已转向数据流、事件链、告警状态机。

## 5. 当前关键约束

- 不要回头做传统 SCADA 功能清单堆砌。
- 不要把 Binding UI 写成普通表单配置。
- 不要把 Action UI 写成按钮行为配置。
- 不要把 Modbus/MQTT 写成 UI 直连协议。
- 不要把 Alarm 写成静态告警列表。
- 不要把 Trend 写成组件内部假曲线。

## 6. 新执行者接手顺序

新聊天窗口、新 AI、新执行者应按以下顺序阅读：

1. `docs/project-brain/vision.md`
2. `docs/project-brain/technical-baseline.md`
3. `docs/project-brain/current-state.md`
4. `docs/project-brain/product-strategy.md`
5. `docs/project-brain/design-language.md`
6. `docs/project-brain/governance.md`
7. `docs/project-brain/ai-executor-rules.md`

然后再阅读具体 PRD、设计稿、Issue 和当前 PR。

## 7. 当前任务判断模板

收到新任务时，先判断：

1. 是产品、设计、代码、验证、发布还是治理任务。
2. 是否属于 V1.0.0.0、V1.1.0.0、V1.2.0.0 或 V2.0.0.0+。
3. 是否影响当前发布稳定性。
4. 是否需要新分支。
5. 是否允许直接推 main。
6. 是否需要创建 PR。
7. 是否需要 CI success。
8. 是否需要宿主机 GUI 验收。
