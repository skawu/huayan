# 调试命令（debug）

## 调用 Skill

- `debug-radar` 技能
- `qt-cmake-qml-debug` 技能

## 输入

- Bug 描述或错误消息
- 构建日志或 QML 错误输出
- 重现步骤

## 执行步骤

1. 运行 `debug-radar` 进行结构化分析：症状、阶段、证据、假设。
2. 若为 Qt/QML/CMake/运行时启动问题，运行 `qt-cmake-qml-debug`。
3. 合并分析结果并提出修复方案。

## 输出

症状、阶段、证据、根因假设、相关文件（含 resources.qrc 和 CMakeLists.txt）、建议修复、验证步骤。

## 禁止

- 不删除日志、断言或错误处理来掩盖问题。
- 不确定根因时不修复。
