## Context

V0.2.0.0 建立了完整的 IEC 61499 后端数据模型。Designer 中存在以下已实现但未串联的模块：

**C++ 控制器（已存在）**：
- `DeviceModelEditorController`（426行）— `QStandardItemModel` 树模型，Q_INVOKABLE load/save/validate/addResource/newDeviceModel
- `CanvasController`（519行）— FB 画布状态管理，QUndoStack，持有独立的 QVariantList 数据副本
- `ProjectDocumentModelAdapter` — DeviceModel ↔ ProjectDocument JSON 桥接

**QML 组件（已挂载到侧边栏但无真实数据）**：
- `DeviceTreePanel` — 显示 Device→Resource→FBNetwork→FunctionBlock 树，已绑定 `deviceModelEditor.treeModel`
- `FBPropertyPanel` — 属性面板，当前 selectedFBDataInputs/Outputs 为硬编码 `[]`
- `FBCanvasItem` — 4000x3000 FB 画布，支持网格/连接绘制/拖放
- `FBComponentLibPanel` — 12 个内置 FB 的组件库
- `ValidationErrorPanel` — 三标签验证结果显示

**核心问题**：所有 QML 面板存在，但未连接到真实数据。树选择不驱动属性显示，FBNetwork 选择不加载到画布。

## Goals / Non-Goals

**Goals:**
- 点击 DeviceTreePanel 中的 FunctionBlock → FBPropertyPanel 显示该 FB 的事件/数据端口
- 点击 DeviceTreePanel 中的 FBNetwork → FBCanvasItem 加载该网络的 FB 和连接
- 补充侧边栏 deviceModel/fbEditor 分支的 title/description/icon handler
- 添加 DeviceModel 创建 UI 入口
- 构建 + 34/34 测试全通过

**Non-Goals:**
- FB 编辑后写回 DeviceModel（V0.3.0.0 后续）
- FB 参数深度编辑（参数值修改）
- FB 类型创建/编辑 UI
- 模型到页面组件映射
- Designer 端到端测试（当前无测试基础设施）

## Decisions

### D1: FB 属性数据暴露方式 — 新增 Q_PROPERTY 而非新 Controller

**选择**：在 `DeviceModelEditorController` 中新增 `selectedFBTypeInfo` (Q_PROPERTY QVariantMap) 和 `selectedFBPorts` (Q_PROPERTY QVariantMap)

**理由**：
- 不需要创建新的 C++ 控制器类
- QVariantMap 可直接被 QML 的 `ListModel` 消费
- `treeSelectionChanged` 信号已存在，只需在 slot handler 中填充新属性
- 数据来源：通过 `m_device->findFB(name)` 定位 FB 实例，通过 `FBTypeRegistry::instance()` 查找类型定义

**替代方案**：创建新的 `FBPropertyController` — 更干净但在 MVP 阶段过度工程

### D2: CanvasController 数据加载 — 新增 loadFromFBNetwork() 方法

**选择**：在 `CanvasController` 中新增 `loadFromFBNetwork(FBNetwork *network)` 方法，将真实的 FBNetwork 数据转换为内部的 QVariantList 格式

**理由**：
- 最小改动：不改变 CanvasController 现有数据模型（仍用 QVariantList 内部存储）
- 不破坏现有 API：`loadFromJson`/`saveToJson` 保持不变
- 可回退：如果 FBNetwork 加载失败，CanvasController 停留在空状态

**替代方案**：使 CanvasController 直接引用 FBNetwork 对象 — 需要重写整个内部状态管理，风险高

### D3: 树选择传递路径 — C++ signal → QML handler

**选择**：`DeviceModelEditorController::treeSelectionChanged` 信号 → QML 中的 `Connections` 元素 → 更新 WorkspacePane 的属性绑定

**理由**：
- DeviceModelEditorController 已有完整的树选择追踪（`m_selectedItemName`, `m_selectedItemType`）
- QML 的 `Connections` 元素是最少的 glue code
- 不需要修改 C++ 的信号/槽架构

### D4: FBNetwork 到 Canvas 的切换 — WorkspacePane 管理状态

**选择**：在 `DesignerWorkspacePane` 中新增 `currentFBNetworkData` 属性，DeviceTreePanel 选择 FBNetwork 时更新，FBCanvasItem 读取该属性

**理由**：
- WorkspacePane 已是模式切换的编排者
- 不需要提升树选择事件到全局
- FB 编辑器模式切换到 FBNetwork 时自动刷新

## Risks / Trade-offs

| Risk | Mitigation |
|------|-----------|
| CanvasController 的 QVariantList 格式与 FBNetwork 的模型结构不完全匹配 | 在 `loadFromFBNetwork()` 中写精确的转换逻辑，与 `saveToJson()` 的输出保持字节一致 |
| QVariantMap 在 QML 中的性能问题（频繁选择切换） | FB 选择是低频操作（用户点击），不是动画帧级刷新，性能不是问题 |
| FBNetwork 中的 FB 未注册到 FBTypeRegistry 时无法加载 | `loadFromFBNetwork()` 遇到未知类型时跳过并 log warning，不崩溃 |
| test_basic_blocks.cpp 的自建 main() 可能在 Designer 测试中产生问题 | 当前 Designer 无测试，MVP 阶段不添加 Designer 测试
