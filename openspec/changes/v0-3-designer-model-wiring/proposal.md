## Why

V0.2.0.0 建立了完整的 IEC 61499 DeviceModel/FunctionBlock 后端数据模型、序列化、注册中心和验证器。Designer 中已有对应的 `DeviceModelEditorController`（C++ 控制器）、`CanvasController`（FB 画布控制器）以及 QML 面板（`DeviceTreePanel`、`FBPropertyPanel`、`FBCanvasItem`）的基础 UI，但这些面板**尚未串联到真实数据**：
- `FBPropertyPanel` 接收硬编码空数据
- `FBCanvasItem` 未连接到 DeviceModel 的 FBNetwork
- 侧边栏"设备模型"和"FB 编辑器"入口缺少完整描述处理

当前是 V0.2.0.0 → V0.3.0.0 的过渡点。将现有零件串联成可用的模型编辑流程，是进入 V0.3.0.0 的最小必要增量。

## What Changes

1. **DeviceTreePanel 选择 → FBPropertyPanel 显示真实数据**：点击树中的 FunctionBlock 节点时，`FBPropertyPanel` 显示该 FB 的事件端口、数据端口和参数信息，替代当前的硬编码 `[]`
2. **DeviceTreePanel 选择 FBNetwork → FBCanvasItem 加载该网络**：点击树中的 FBNetwork 节点时，`FBCanvasItem` 加载该网络的 FB 和连接数据（通过 CanvasController 读取 DeviceModel 的 FBNetwork）
3. **侧边栏 section handler 补充**：为 `DesignerWorkspacePane` 和 `HyDesignerWindow` 添加 `"deviceModel"` 和 `"fbEditor"` 分支的 `sidebarSectionTitle`/`sidebarSectionDescription`/`sidebarSectionIcon` 处理
4. **DeviceModel 创建 UI**：在设备模型编辑模式下添加调用 `deviceModelEditor.newDeviceModel(name)` 的按钮或对话框入口

## Capabilities

### New Capabilities
- `device-model-editor`: Designer 中的 IEC 61499 设备模型编辑功能，包括 DeviceTreePanel 树视图选择、FBPropertyPanel 属性展示、ValidationErrorPanel 验证结果
- `fb-canvas-editor`: Designer 中的功能块画布编辑功能，包括 FBCanvasItem 加载真实 FBNetwork、FBComponentLibPanel 拖拽添加

### Modified Capabilities
<!-- No existing specs to modify -->

## Impact

- **designer/src/editor/DeviceModelEditorController.h/.cpp**：新增 API 暴露 FB 类型定义信息（event/data ports）、FBNetwork 数据给 CanvasController
- **designer/src/canvas/CanvasController.h/.cpp**：支持从 DeviceModel 的 FBNetwork 加载数据（替代当前独立 QVariantList 副本）
- **designer/qml/components/DesignerWorkspacePane.qml**：串联选择信号 → 属性显示
- **designer/qml/components/FBPropertyPanel.qml**：接收真实数据而非硬编码空数组
- **designer/qml/components/DeviceTreePanel.qml**：扩展树选择信号处理
- **designer/qml/app/HyDesignerWindow.qml**：补充 section handler 分支
<!-- OMO_INTERNAL_INITIATOR -->
