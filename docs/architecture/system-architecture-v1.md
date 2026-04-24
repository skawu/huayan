# 华颜 V1 系统架构

## 1. 架构目标
华颜 V1.0.0.0 的系统架构目标是建立可长期维护的运行主链：
1. Designer 与 Runtime 职责清晰分离。
2. `ProjectDocument` 作为统一工程文件主链。
3. QML 不直接连接设备或协议。
4. Runtime 通过 `RuntimeDataBridge` 统一读取和分发 tags。
5. 后续协议层接在桥接层下游，不破坏现有 QML 结构。

## 2. 顶层分层
### 2.1 Designer 层
- 负责工程编辑、工程打开/保存、组件与属性编辑。
- 输出统一 `ProjectDocument`。

### 2.2 Runtime 层
- 负责页面渲染、`BindingModel/ActionModel` 执行。
- 加载 `ProjectDocument` 后创建运行实例。
- 通过 `runtimeDataBridge` 暴露运行态 tags。

### 2.3 Shared/Core 层
- 包含 `ProjectDocument`、模型对象、Metadata Registry。
- 包含 `ITagService` 与 `RuntimeDataBridge` 数据桥接能力。

### 2.4 协议扩展层（后续）
- 当前位置仅定义边界，不做真实协议实现。
- 后续 OPC UA / Modbus TCP / 其他协议适配器接入 `ITagService` 实现层。

## 3. RuntimeDataBridge 数据主链
当前正式链路：

```text
ProjectDocument.tags
  -> ITagService (StaticTagService / MockTagService)
  -> RuntimeDataBridge
  -> HyRuntimeScene binding/action
  -> Runtime QML components
```

本轮增强点：
1. `RuntimeDataBridge` 增加 `readTagValue(name, sourcePath, fallback)`。
2. 支持按 `sourcePath` 读取对象/数组路径（如 `value.title`、`value.0`）。
3. 初始化输出 tag 类型统计日志，便于验证数据覆盖。
4. `HyRuntimeScene` 在绑定执行时优先通过桥接层读取路径值并应用。

## 4. QML 与设备边界
1. QML 只消费 `runtimeDataBridge` 暴露的数据，不直连设备。
2. `BindingModel` 通过 `sourceRef + sourcePath` 读取运行态值。
3. `ActionModel` 的 `writeTag` 通过桥接层回写到 tag service。

## 5. V1 样例在架构中的作用
正式样例：`examples/projects/v1/huayan-v1-baseline.huayan.json`

作用：
1. 验证 `ProjectDocument` 加载链。
2. 验证 `RuntimeDataBridge` 对 `string/number/bool/array/object` 的数据消费。
3. 验证 `bindingModels` 与 `actionModels` 的运行态生效。

## 6. 测试与回归入口
1. `tools/validation/regression/Invoke-ProjectOpenSaveRuntimeLoop.ps1`
2. `tools/validation/regression/Invoke-V1RuntimeDataBridgeCheck.ps1`
3. `tools/product/Invoke-ProductPipeline.ps1`

以上入口用于覆盖工程闭环与桥接数据链最小回归。
