# 示例：新 QML 组件未在 resources.qrc 注册

## 场景

开发者添加一个 CustomButton.qml 并在 main.qml 中使用。构建成功但组件不可见。

## 输入素材

- 新增：runtime/components/CustomButton.qml
- 修改：runtime/main.qml
- resources.qrc

## 调用 Skill

- `qt-cmake-qml-debug`

## 执行步骤

1. 检查 resources.qrc 中是否有 CustomButton.qml。
2. 若缺失，添加 `<file>components/CustomButton.qml</file>` 到 resources.qrc。
3. 重建（cmake --build build）。
4. 重新运行并确认组件渲染。

## 预期输出

resources.qrc 更新。重建后运行时正确渲染。

## 禁止

- 不跳过 resources.qrc — 最常见的 QML 问题。

## 检查点

- [ ] resources.qrc 已更新
- [ ] QML import 路径已验证
- [ ] 若模块导出，qmldir 已更新
