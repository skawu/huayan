# 华颜产品总设计 V1

## 1. 产品定位

华颜 V1 是可开源版本交付的工业 SCADA 第一版，核心是产品工程、组态闭环、运行监控和交付链，而不是页面原型集合。

## 2. 顶层骨架

- 产品工程：Qt 6 / CMake / 正式目录 / install / package
- 组态平台：Designer -> ProjectDocument -> Runtime
- 设计系统：令牌、基础组件、正式命名体系
- 关键界面：3 张 P0 关键页面
- 样例工程：正式 V1 样例与回归样例

## 3. 当前正式入口

- Designer：`designer/qml/app/HyDesignerApp.qml`
- Runtime：`runtime/qml/app/HyRuntimeApp.qml`

## 4. 当前正式目录

- `designer/qml/components/`
- `runtime/qml/components/`
- `shared/core/`
- `shared/qml/theme/`
- `examples/projects/v1/`
- `examples/projects/regression/`
- `tools/product/`
- `tools/validation/`

## 5. 中长期路线

IEC 61499 / 4diac 仍保留在中长期扩展路线中，但不抢当前 V1 开源版本主线。
