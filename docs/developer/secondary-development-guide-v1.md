# 华颜 V1 二次开发指南

## 1. 核心对象关系
1. 工程主链：`ProjectDocument -> ProjectModel -> PageModel -> WidgetInstanceModel`
2. 绑定与动作：`BindingModel` / `ActionModel`
3. 运行时数据：`ITagService -> RuntimeDataBridge`
4. 组件定义：`ComponentMetadata` + `runtimeEntry`

## 2. 正式入口
1. Designer C++：`designer/src/designer_entry.cpp`
2. Designer QML root：`designer/qml/app/HyDesignerApp.qml`
3. Runtime C++：`runtime/src/main.cpp`
4. Runtime QML root：`runtime/qml/app/HyRuntimeApp.qml`

## 3. 工程打开/保存链
1. `ProjectDocumentController::loadProject()` 负责读取工程。
2. `ProjectDocumentController::saveProject()` 负责写入工程。
3. Designer 中编辑结果回写 `ProjectDocument` 后保存。

## 4. Runtime 加载链
1. Runtime 通过 `--project <file>` 加载工程。
2. 优先识别 `ProjectDocument` 结构。
3. `runtimeEntry + properties + bindingModels + actionModels` 进入运行态解析。

## 5. RuntimeDataBridge 边界
1. QML 不直接连接设备协议。
2. Runtime 通过 `runtimeDataBridge` 读写标签值。
3. `bindingModels.sourceRef` 对齐 tags，`writeTag` 动作走桥接层。

## 6. Metadata 接入
1. 新组件需在 metadata 注册：
   - type/title/category
   - runtimeEntry
   - defaultProperties
   - editableProperties
   - bindableProperties
   - actions
2. Designer 与 Runtime 以 metadata 为主链，保留兼容回退。

## 7. 最小闭环验证路径
1. Designer 打开正式样例：`examples/projects/v1/huayan-v1-baseline.huayan.json`
2. 保存到新路径（闭环产物）
3. Runtime 用 `--project` 加载该保存产物
4. 确认 `pages/items/tags/bindingModels/actionModels` 保留

## 8. 测试与验证基线
1. `tests/README.md`
2. `tests/smoke/Invoke-MinimalBaseline.ps1`
3. `tests/unit/test_runtimedatabridge.cpp`
4. `tools/validation/regression/Invoke-ProjectOpenSaveRuntimeLoop.ps1`
