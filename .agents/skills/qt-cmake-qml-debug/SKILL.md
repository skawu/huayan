---
name: qt-cmake-qml-debug
description: Debug Qt/CMake/QML build and runtime issues systematically for Huayan Runtime and Designer projects.
---

## Purpose

提供 Huayan 项目 Qt/CMake/QML 构建与运行时问题的系统化调试流程，覆盖 QML 加载、CMake 配置、Runtime 启动、resources.qrc 注册等常见故障场景。

## When to use

- QML 文件加载失败或模块未找到。
- Runtime / Designer 构建失败。
- CMake 配置错误（target、依赖、include 路径）。
- 新增 .qml 文件后未在 resources.qrc 或 qmldir 中注册。
- 启动链路异常（rootObjects 返回空、故障回退页面未加载）。

## Inputs

- 失败的构建日志（cmake --build 输出）或启动日志。
- 涉及的 .qml 文件路径。
- 涉及的 CMakeLists.txt 文件路径。
- 涉及的 resources.qrc 文件路径。

## Outputs

- 根因诊断结论（一行摘要 + 详细说明）。
- 修复后验证通过的构建日志或启动日志。
- 必要时更新受影响文件的 diff。
- 调试证据路径：`build/` 目录下的构建日志、运行时 stderr 输出。

## Steps

1. **读取失败日志**：从构建输出或 Runtime stderr 中提取错误信息，定位失败文件和行号。
2. **检查 QML 文件注册**：遍历 resources.qrc 确认目标 .qml 已声明；遍历模块目录确认 qmldir 包含该文件。
3. **检查 QML import 路径**：查看 QQmlEngine::addImportPath() 调用，确认导入路径指向正确的 QML 模块目录。
4. **检查 CMakeLists.txt**：逐 target 检查源文件列表是否包含新文件，链接库是否完整，include 目录是否正确。
5. **检查 Runtime 启动链路**：验证 rootObjects() 非空，验证故障回退页面在出错时可加载，检查 QML engine warnings 输出。
6. **验证修复**：重新构建并启动，确认原错误消失且无新增警告。

## QA Scenarios

### Scenario: 新增 QML 组件后构建成功但运行时白屏

- **Tool**: cmake, SCADARuntime 启动
- **Preconditions**: 新增 BarChart.qml 文件，resources.qrc 未更新
- **Steps**:
  1. 启动 Runtime，观察白屏
  2. 检查 resources.qrc 是否包含 BarChart.qml
  3. 添加 `<file>BarChart.qml</file>` 到 resources.qrc
  4. 重新构建并启动
- **Expected Result**: 组件正常显示
- **Evidence**: 修改前后的 resources.qrc diff、构建日志 exit 0、Runtime 启动截图

### Scenario: CMake 构建报 "No rule to make target"

- **Tool**: cmake --build build
- **Preconditions**: CMakeLists.txt 中源文件路径与实际文件路径不一致
- **Steps**:
  1. 读取构建错误中的缺失文件路径
  2. 检查文件系统中实际文件位置
  3. 修正 CMakeLists.txt 中对应的源文件路径
  4. 重新运行 cmake -B build && cmake --build build
- **Expected Result**: 构建成功，exit code 0
- **Evidence**: 修正后的 CMakeLists.txt diff、构建日志 exit 0
