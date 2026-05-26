# 示例：Runtime 启动失败（rootObjects() 返回空）

## 场景
修改 QML 入口文件后，rootObjects() 返回空列表，Runtime 显示空白窗口。

## 输入材料
- 修改文件：runtime/main.qml（示例路径）
- 错误日志：`qrc:/main.qml: module "Huayan.Controls" is not installed`（示例）
- resources.qrc 清单

## 调用技能
- `qt-cmake-qml-debug`

## 执行步骤
1. 检查 resources.qrc 中是否包含新 QML 文件条目。
2. 检查 QQmlEngine::addImportPath() 中的 QML 导入路径。
3. 验证导入模块是否存在于 build 输出目录。
4. 检查 qmldir 中的模块注册。

## 预期输出
诊断：缺少导入路径。修复：添加导入路径或安装模块。验证：确认 rootObjects() 返回一个对象。

## 禁止
- 不得移除故障回退页面。
- 不得绕过 QML 引擎设置。

## Huayan 检查点
- [ ] resources.qrc 已检查
- [ ] CMakeLists.txt 已检查新 QML 资源
- [ ] rootObjects() 已验证
- [ ] 故障页面在失败时加载
