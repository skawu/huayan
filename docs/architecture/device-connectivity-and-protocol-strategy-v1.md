# 华颜 V1 设备连接与协议策略

## 1. V1 当前范围
1. V1 不实现真实设备协议驱动。
2. V1 先完成 RuntimeDataBridge 作为运行态数据入口。
3. 样例工程通过 `tags` + `bindingModels` + `actionModels` 验证数据链路。

## 2. 当前数据桥接能力
1. RuntimeDataBridge 管理 tags 内存态。
2. 支持 `string/number/bool/array/object` 基础类型。
3. 支持 `sourcePath` 路径读取（如 `value.title`、`value.0.message`）。
4. Runtime 页面通过 bridge 驱动字段显示与动作回写。

## 3. 边界原则
1. QML 层不直接连接设备。
2. 协议接入层必须位于 RuntimeDataBridge 下游。
3. 协议层输出统一 tag 数据后再由 bridge 提供给上层。

## 4. 后续方向（非本轮）
1. 在 bridge 下游增加协议适配器（如 Modbus/MQTT 等）。
2. 保持上层页面/组件不感知具体协议实现。
