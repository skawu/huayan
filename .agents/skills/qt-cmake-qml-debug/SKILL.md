# qt-cmake-qml-debug（Qt/CMake/QML 调试）

## 描述

调试 Huayan 项目的 Qt/CMake/QML/resources.qrc/Runtime/Designer 启动与构建问题。

## 输入

- 错误描述或错误日志
- 构建日志
- QML 运行时错误输出

## 处理步骤

### Phase 1：识别症状

- 构建错误：CMake 配置失败、编译失败、链接错误
- QML 错误：模块未安装、组件未定义、属性绑定循环
- 资源问题：文件未在 resources.qrc 中注册
- 运行时问题：rootObjects() 为空、启动黑屏、Crash

### Phase 2：定位根因

- 检查 resources.qrc — 新 QML 文件必须在此注册
- 检查 CMakeLists.txt — 新源文件或资源需在对应 target 中注册
- 检查 QML import 路径 — QQmlEngine::addImportPath() 确认
- 检查 qmldir — 模块导出确认

### Phase 3：修复验证

- 资源添加后重建（cmake --build build）
- 验证 rootObjects() 返回正确数量
- 验证错误页面 fallback 正常工作

## 输出

诊断报告包含：症状、根因、修复步骤、验证步骤。

## 约束

- 不删除日志、断言或错误处理来掩盖问题。
- 不绕过 QML 引擎初始化流程。
