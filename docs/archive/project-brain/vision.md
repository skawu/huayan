# Huayan Project Brain：愿景

> 版本：V1.2
> 最后更新：2026-05-07

---

## 1. 最高定位

Huayan 当前以工业 HMI/SCADA 为切入点。

Huayan 的长期定位不是普通 SCADA，也不是监控面板集合，而是：

**基于 Qt 6.8.3 / QML 的模型驱动分布式工业应用平台。**

HMI/SCADA 是当前最直接的入口形态，用于承载页面、监控、告警、趋势、运行态交互与工程配置；但这些只是平台能力的首个落点，不是 Huayan 的最终边界。

## 2. 项目边界

Huayan 不是下列任一项目的别名：

- 不是“SCADA 页面项目”
- 不是“监控面板项目”
- 不是“只做若干工业页面的原型工程”
- 不是“只提供控件拼装的 QML UI 工程”

Huayan 要解决的是：

- 工程模型定义
- 运行模型消费
- 组件元数据统一
- 数据流与事件流
- 协议接入边界
- Designer / Runtime 双端协作
- 分布式工业应用的长期演进能力

## 3. 固定技术路线

必须坚持：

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
- 不把 Designer 改成 Web 应用
- 不把 Runtime 改成浏览器壳
- 不用 React / Vue / Electron 替代 Designer 或 Runtime 主线
- 不让 QML 组件直接连接真实协议

## 4. 长期路线

Huayan 的长期演进主线是：

```text
ProjectDocument
  -> Metadata
  -> DataFlow
  -> EventFlow
  -> ProtocolAdapter
  -> AlarmState
  -> TrendService
  -> RuntimeGraph
  -> ServiceGraph
  -> Distributed Runtime
```

这意味着：

- 页面只是模型与组件能力的呈现结果
- SCADA 是平台落地的第一入口
- 平台最终目标是支撑更多工业应用形态，而不止监控页面

## 5. 执行规则

任何 AI / 执行者不得将 Huayan 简化定义为：

- “SCADA 页面项目”
- “监控面板项目”
- “若干工业页面集合”

统一口径必须是：

**Huayan 当前以工业 HMI/SCADA 为切入点，但长期定位是基于 Qt 6.8.3 / QML 的模型驱动分布式工业应用平台。**

若后续需求、PR、Issue、文档与此口径冲突，应以本定位为准进行裁决。
