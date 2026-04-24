# 华颜 V1 二次开发指南

## 1. 核心对象关系
1. 工程主链：`ProjectDocument -> ProjectModel -> PageModel -> WidgetInstanceModel`
2. 绑定与动作模型：`BindingModel` / `ActionModel`
3. 运行时数据链：`ITagService -> RuntimeDataBridge`
4. 组件定义链：`metadata -> runtimeEntry -> Runtime component`

## 2. 正式入口
1. Designer C++：`designer/src/designer_entry.cpp`
2. Designer QML root：`designer/qml/app/HyDesignerApp.qml`
3. Runtime C++：`runtime/src/main.cpp`
4. Runtime QML root：`runtime/qml/app/HyRuntimeApp.qml`

## 3. ProjectDocument 工程链
1. 打开工程：`ProjectDocumentController::loadProject()`
2. 保存工程：`ProjectDocumentController::saveProject()`
3. Runtime 加载：`--project <file>` 后读取 `ProjectDocument`

## 4. RuntimeDataBridge 使用要点
1. QML 不直连设备，统一经由 `runtimeDataBridge`。
2. `runtimeDataBridge.readTagValue(name, sourcePath, fallback)` 支持路径读取。
3. `runtimeDataBridge.updateTagValue(name, value)` 统一写回。
4. `BindingModel.sourceRef + sourcePath` 与 tags 对齐。

## 5. 组件 metadata 接入
新增组件时需在 `ComponentMetadataRegistry` 注册：
1. `type/title/category/designerGroup`
2. `runtimeEntry`
3. `defaultProperties/editableProperties`
4. `bindableProperties/actions`

## 6. 最小闭环验证
1. Designer 打开正式样例：`examples/projects/v1/huayan-v1-baseline.huayan.json`
2. 保存到新路径（闭环产物）
3. Runtime 用 `--project` 加载保存产物
4. 验证字段：
   - pages
   - items
   - tags
   - bindingModels
   - actionModels

## 7. 回归入口
1. `tools/validation/regression/Invoke-ProjectOpenSaveRuntimeLoop.ps1`
2. `tools/validation/regression/Invoke-V1RuntimeDataBridgeCheck.ps1`
