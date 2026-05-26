# qt-cmake-qml-debug（Qt/CMake/QML 调试）

## 用途
解决 Huayan 特有的 Qt/CMake/QML/resources.qrc/Runtime/Designer 启动和构建问题。

## 执行步骤
### 1. QML 加载失败
- 检查 resources.qrc 是否包含目标 .qml 文件。
- 检查 QQmlEngine::addImportPath() 中的导入路径。
- 检查 qmldir 中模块注册。
- 检查 build 输出目录是否存在对应模块。

### 2. Runtime 启动失败
- 检查 rootObjects() 返回值。
- 检查故障回退页面是否加载。
- 检查启动日志是否包含错误信息。

### 3. CMakeLists.txt
- 每个 target 的源文件列表是否正确。
- 新增 .qml 文件是否已加入 resources.qrc。
- 新增依赖是否已链接。

## 禁止
- 不得删除日志、断言或错误处理来掩盖问题。
- 不得绕过 QML 引擎设置。

## Huayan 检查点
- [ ] resources.qrc 已检查
- [ ] CMakeLists.txt 已检查
- [ ] rootObjects() 已验证
- [ ] 故障页面在失败时加载
