# 华颜 V1 二次开发指南（最小可执行版）

## 1. 目标

本文档面向二次开发者，说明 V1.0.0.0 的正式扩展入口与边界，避免沿用历史临时路径。

## 2. 正式入口

- Designer C++ 入口：`designer/src/designer_entry.cpp`
- Designer QML root：`designer/qml/app/HyDesignerApp.qml`
- Runtime C++ 入口：`runtime/src/main.cpp`
- Runtime QML root：`runtime/qml/app/HyRuntimeApp.qml`

## 3. 核心主链

### 3.1 工程模型主链

`ProjectDocument -> ProjectModel/PageModel/WidgetInstanceModel -> Designer/Runtime`

### 3.2 结构化模型主链

- 绑定模型：`BindingModel`
- 动作模型：`ActionModel`

Designer 保存与 Runtime 读取均优先走 `BindingModel` / `ActionModel`，并保留旧字段兼容回退。

### 3.3 运行时数据主链

`ITagService -> RuntimeDataBridge -> HyRuntimeScene(binding/action) -> 组件显示`

约束：

1. QML 不直接连接设备或协议实现
2. 协议层后续接在 `ITagService` 实现层
3. 运行态点位统一经由 `RuntimeDataBridge` 访问

## 4. 如何新增组件

1. 在正式组件目录新增 QML（`designer/qml/components/` 或 `runtime/qml/components/`）
2. 更新 `qmldir` 与 `resources.qrc`
3. 在 `shared/core/metadata/componentmetadata.cpp` 注册 metadata
4. 补齐 `runtimeEntry/defaultProperties/editableProperties/bindableProperties/actions`
5. 使用正式样例工程验证运行路径

## 5. 如何接入 Runtime 渲染

1. 在 metadata 注册 `runtimeEntry`
2. 确保 Runtime 可按 `runtimeEntry` 创建实例
3. binding/action 通过 `bindingModels/actionModels` 生效
4. `writeTag` 必须通过 `RuntimeDataBridge -> ITagService`

## 6. 样例工程接入

正式样例路径：

- `examples/projects/v1/huayan-v1-baseline.huayan.json`

接入要求：

1. 至少一组业务 tags
2. 至少一组 `bindingModels`
3. 至少一组 `actionModels`
4. Runtime 可通过 `--project` 直接加载

## 7. 新测试目录基线

当前测试目录：

- `tests/README.md`
- `tests/smoke/README.md`
- `tests/smoke/Invoke-MinimalBaseline.ps1`
- `tests/unit/test_runtimedatabridge.cpp`

说明：旧测试目录已退役，新目录以“可执行最小基线 + 逐步扩展”为原则。

## 8. 构建与验证基线（仅顶层 build）

1. `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/mingw_64`
2. `cmake --build build --parallel 4`
3. `cmake --install build`
4. `tools/validation/smoke/Invoke-DesignerSmoke.ps1`
5. `tools/validation/smoke/Invoke-RuntimeSmoke.ps1`
6. `tools/product/Invoke-ProductPipeline.ps1`

## 9. 扩展边界

当前允许：

1. 组件扩展
2. metadata 扩展
3. Runtime 数据桥接层扩展
4. 正式样例工程扩展

当前不做：

1. 真实协议栈实现
2. IEC 61499 / 4diac 功能接入
3. 脱离 `ProjectDocument` 的旁路实现
