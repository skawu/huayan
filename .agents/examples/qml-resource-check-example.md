# 示例：新 QML 组件未在 resources.qrc 中注册

## 场景
开发添加 CustomButton.qml 并在 main.qml 中使用。构建成功但组件不可见。

## 输入材料
- 新文件：runtime/components/CustomButton.qml（示例路径）
- 修改文件：runtime/main.qml
- resources.qrc

## 调用技能
- `qt-cmake-qml-debug`

## 执行步骤
1. 检查 resources.qrc 中是否有 CustomButton.qml。
2. 添加 `<file>components/CustomButton.qml</file>` 到 resources.qrc。
3. 重新构建（`cmake --build build`）。
4. 重新运行确认组件渲染正常。

## 预期输出
resources.qrc 已更新。重新构建后运行时渲染正确。

## 禁止
- 不得跳过 resources.qrc — 最常见的 QML 问题。

## Huayan 检查点
- [ ] resources.qrc 已更新
- [ ] QML 导入路径已验证
- [ ] 若为模块导出则 qmldir 已更新
