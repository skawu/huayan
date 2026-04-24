# 华颜 V1 设备连接与协议策略

## 1. 当前版本边界

V1.0.0.0 不做真实协议实现，不直接连接 PLC/传感器。当前目标是把运行时数据入口和设备接入边界立稳。

核心边界：

1. QML 不直接连设备
2. Runtime 通过 `RuntimeDataBridge` 统一读写点位
3. 真实协议层后续接在 `ITagService` 实现层之下

## 2. 当前可用数据链

当前正式数据链：

```text
ProjectDocument.tags
  -> ITagService (StaticTagService / MockTagService)
  -> RuntimeDataBridge
  -> HyRuntimeScene binding/action
  -> Runtime QML 组件显示与交互
```

说明：

- `RuntimeDataBridge` 负责运行态点位缓存、读写与订阅入口
- `HyRuntimeScene` 优先消费 `runtimeDataBridge`，并保留旧 `tagManager` 兼容回退
- `writeTag` action 通过桥接层写回点位值

## 3. V1 样例对齐策略

正式样例 `examples/projects/v1/huayan-v1-baseline.huayan.json` 已按桥接思路对齐：

1. 一组业务 tag（`plant_status`、`dispatch_mode`、`alarm_count`、`throughput_tph`）
2. 一组数组型 tag（`overview_summary_items`、`video_monitor_items`、`video_alarm_rows`）
3. bindingModels 统一用 `sourceRef` 指向 tag
4. actionModels 统一走 `writeTag` / `switchPage`

这保证 Runtime 可在无真实协议的前提下验证“运行态数据入口 + 页面执行链”。

## 4. 未来协议接入位置（V1.1+）

### 4.1 推荐分层

1. 协议适配层（OPC UA、Modbus TCP、厂商私有协议）
2. 数据采集层（轮询、订阅、质量码、时间戳）
3. `ITagService` 实现层（统一写入 RuntimeDataBridge）

### 4.2 不变原则

- 不把协议代码塞进 QML
- 不把协议细节暴露给 BindingModel/ActionModel
- Runtime 始终只面向桥接层接口

## 5. 版本策略

### V1.0.0.0

- 完成运行时数据桥接骨架
- 完成样例工程与桥接链路对齐
- 不做真实设备协议

### V1.1+

- 增量接入真实协议实现
- 保持 RuntimeDataBridge 与 QML 接口稳定
- 逐步引入质量码、时间戳、批量订阅能力
