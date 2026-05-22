# 应用入口与启动链

## 1. Designer

- C++ 入口：`designer/src/designer_entry.cpp`
- 正式 QML root：`qrc:/designer/qml/app/HyDesignerApp.qml`
- 正式窗口实现：`qrc:/designer/qml/app/HyDesignerWindow.qml`

## 2. Runtime

- C++ 入口：`runtime/src/main.cpp`
- 正式 QML root：`qrc:/runtime/qml/app/HyRuntimeApp.qml`
- 正式窗口与场景实现：
  - `qrc:/runtime/qml/app/HyRuntimeWindow.qml`
  - `qrc:/runtime/qml/app/HyRuntimeScene.qml`

## 3. 结论

- 顶层 `src/`、`runtime/RuntimeShell.qml`、`runtime/RuntimeProjectScene.qml` 已退出正式启动链。
- 正式启动链只认 `designer/qml/app/` 与 `runtime/qml/app/`。
