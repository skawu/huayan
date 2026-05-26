# 示例：运行时启动失败（rootObjects() 为空）

## 场景

修改 QML 入口文件后，`rootObjects()` 返回空列表，运行时显示空白窗口。

## 输入素材

- 修改文件：runtime/main.qml
- 错误日志：`module "Huayan.Controls" is not installed`
- resources.qrc 列表

## 调用 Skill

- `qt-cmake-qml-debug`

## 执行步骤

1. 检查 resources.qrc 是否有新的 QML 文件。
2. 检查 QQmlEngine::addImportPath() 中的 QML import 路径。
3. 验证导入模块在构建输出中存在。
4. 检查 qmldir 模块注册。

## 预期输出

诊断：缺失 import 路径。修复：添加 import 路径或安装模块。验证：确认 rootObjects() 返回一个对象。

## 检查点

- [ ] resources.qrc 已检查
- [ ] CMakeLists.txt 已检查新 QML 资源
- [ ] rootObjects() 已验证
- [ ] 错误页面在故障时已测试
