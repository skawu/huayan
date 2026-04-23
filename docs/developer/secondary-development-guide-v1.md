# 华颜 V1 二次开发指南（骨架）

## 1. 项目结构概览

- Designer：`designer/`
- Runtime：`runtime/`
- Shared/Core：`shared/`
- 样例工程：`examples/projects/`
- 验证与交付脚本：`tools/validation/`、`tools/product/`

## 2. 正式入口说明

- Designer C++：`designer/src/designer_entry.cpp`
- Designer QML root：`designer/qml/app/HyDesignerApp.qml`
- Runtime C++：`runtime/src/main.cpp`
- Runtime QML root：`runtime/qml/app/HyRuntimeApp.qml`

## 3. 如何新增组件

1. 在正式组件目录新增 QML 文件（Designer 或 Runtime）
2. 更新 `qmldir` 与 `resources.qrc`
3. 接入页面模板或场景编排层
4. 补齐最小 smoke 验证

## 4. 如何接入 metadata

1. 在组件元数据注册入口补充 descriptor
2. 填写 `type/title/category/designerGroup/runtimeEntry`
3. 补齐 `defaultProperties/editableProperties/bindableProperties/actions`
4. 绑定与动作模型分别进入 `BindingModel` 与 `ActionModel`
5. 对应数据最终进入 `ProjectDocument`
6. 保持旧链路兼容

## 5. 如何接入 Runtime 显示

1. 在 Runtime 渲染入口注册 `runtimeEntry`
2. 确认实例默认属性与工程属性合并策略
3. 验证 `bindingModels/actionModels` 的读取与执行

## 6. 如何接入样例工程

1. 在 `examples/projects/v1/` 增加或更新正式样例
2. 确保 Runtime 可直接加载
3. 需要时补充 regression 样例

## 7. 构建与验证基线

- configure：`cmake -S . -B build`
- build：`cmake --build build --parallel 4`
- install：`cmake --install build`
- smoke：Designer/Runtime install 后短时验证
- regression：`tools/validation/` 下脚本
- pipeline：`tools/product/Invoke-ProductPipeline.ps1`

## 8. 后续扩展边界

- 允许：组件、元数据、Runtime 执行链、样例工程
- 后续规划：协议/设备接入、IEC 61499 / 4diac
- 当前约束：不破坏 V1 主链，不做大爆炸重构
