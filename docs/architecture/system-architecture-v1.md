# 华颜 V1 系统架构

## 1. 架构目标

华颜 V1.0.0.0 是桌面型工业 SCADA 产品，不是页面原型。当前系统架构要同时满足：

1. Designer 与 Runtime 职责清晰
2. ProjectDocument 作为正式工程文件主链
3. QML 不直接连接真实设备
4. Runtime 通过统一数据桥接层消费运行态点位
5. 后续协议层可在不破坏 QML 的前提下接入

## 2. 顶层分层

### 2.1 Designer 层

- 负责工程编辑、样例打开/保存、组件插入、属性编辑
- 产出 `ProjectDocument`
- 不直接承担设备接入逻辑

### 2.2 Runtime 层

- 负责页面渲染、BindingModel/ActionModel 执行
- 读取 `ProjectDocument`
- 通过 `RuntimeDataBridge` 统一读取/写回点位

### 2.3 Shared/Core 层

- ProjectDocument / ProjectModel / PageModel / WidgetInstanceModel
- ComponentMetadata / WidgetFactory
- TagService / RuntimeDataBridge

### 2.4 未来设备接入层

- 当前版本只立边界，不实现真实协议
- 未来 OPC UA / Modbus TCP / 其它协议适配器统一接在 Runtime 数据桥接层之下

## 3. 运行时数据主链

当前正式主链：

```text
ProjectDocument
  -> Runtime
  -> RuntimeDataBridge
  -> ITagService
  -> QML Binding / Action 执行
```

说明：

1. `ITagService` 负责点位注册、读写、通知
2. `RuntimeDataBridge` 负责运行态缓存、统一订阅入口、QML 可访问边界
3. QML 只读取 `runtimeDataBridge` 暴露的点位值，不直接访问设备协议

## 4. QML 与设备边界

### 4.1 当前原则

- QML 不直接建 socket
- QML 不直接访问 OPC UA / Modbus / PLC
- QML 只消费运行态点位、属性和动作

### 4.2 当前最小实现

- `runtime/src/main.cpp` 初始化 `ITagService`
- `RuntimeDataBridge` 包装 `ITagService`
- `runtime/qml/app/HyRuntimeScene.qml` 优先通过 `runtimeDataBridge` 完成 binding/action 的读取与写回

## 5. 正式样例工程在系统中的位置

正式 V1 样例：

- `examples/projects/v1/huayan-v1-baseline.huayan.json`

它承担三件事：

1. 验证 ProjectDocument 主链
2. 验证 RuntimeDataBridge 对点位值的消费
3. 验证 release / smoke / package 的正式样例输入

## 6. 测试与验证位置

### 6.1 正式验证脚本

- `tools/validation/`
- `tools/product/`

### 6.2 新测试目录

- `tests/`
- `tests/smoke/Invoke-MinimalBaseline.ps1`

这套结构负责把“目录存在但不可用”的旧测试状态，收口成当前正式最小可执行基线。

## 7. 当前未完成但已立边界的部分

1. 真实协议适配层尚未实现
2. RuntimeDataBridge 目前仍以上层静态/样例点位为主
3. 更深的数据质量、时间戳、批量订阅能力留到后续阶段扩展
