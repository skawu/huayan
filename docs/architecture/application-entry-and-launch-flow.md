# 应用入口与启动链路

## 文档目的

本文档说明 Huayan 项目当前的正式产品启动链、开发期 smoke-test 路径，以及后续向更清晰 Qt 6 / CMake 工程结构迁移的方向。

## 正式产品启动链

### Designer

- C++ 入口：`designer/src/designer_entry.cpp`
- 正式活跃 QML root：`qrc:/designer/qml/app/DesignerApp.qml`
- 兼容壳入口：`qrc:/src/DesignerShell.qml`
- 说明：`DesignerApp.qml` 已作为正式活跃 root，旧 `DesignerShell.qml` 暂时保留为兼容壳与历史实现承载点

### Runtime

- C++ 入口：`runtime/src/main.cpp`
- 正式活跃 QML root：`qrc:/runtime/qml/app/RuntimeApp.qml`
- 兼容壳入口：`qrc:/runtime/RuntimeShell.qml`
- 说明：`RuntimeApp.qml` 已作为正式活跃 root，旧 `RuntimeShell.qml` 暂时保留为兼容壳与历史实现承载点

## 开发期验证路径

### Designer smoke-test

- `qml.exe src/DesignerShell.qml`

### Runtime smoke-test

- `qml.exe runtime/RuntimeShell.qml`

说明：

- 这两条路径只服务开发期快速验证
- 目标是检查启动、资源解析、基础渲染是否正常
- 它们不是正式产品入口，也不代表未来发布态启动方式

## 正式产品路径 vs 开发验证路径

### 正式产品路径

- 由顶层 CMake 构建
- 由 C++ 入口启动
- 通过 qrc 中注册的正式入口 QML 装载
- 通过 install / deploy / package 形成可交付产物

### 开发验证路径

- 由 `qml.exe` 或短时 smoke-test 触发
- 主要服务 QML 可启动性、资源链和回归检查
- 不承担正式安装、部署或打包语义

## install / deploy / package 在启动链中的位置

- install：把构建产物安装到目标前缀，默认收口到 `build/install`
- deploy：补齐运行依赖，形成可执行目录
- package：基于 install / deploy 产物生成 ZIP / TGZ，以及后续的 NSIS / DEB / RPM 包

## 当前迁移方向

- `src/` 继续降级为 Designer 兼容壳与历史实现目录
- `designer/qml/app/` 作为 Designer 正式活跃 QML root
- `runtime/qml/app/` 作为 Runtime 正式活跃 QML root
- `designer/qml/` 与 `runtime/qml/` 继续吸收活跃入口和辅助组件
- `runtime/` 继续拆分场景和页面分发逻辑

## 当前结论

- 正式产品启动链已经清楚
- `qml.exe` 验证链已经清楚
- install / deploy / package 已进入产品主线，不再只是开发辅助动作
