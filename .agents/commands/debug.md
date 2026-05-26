# debug（调试命令）

## 调用技能
- `debug-radar`
- `qt-cmake-qml-debug`

## 输入
- Bug 描述或错误信息
- 构建日志或 QML 错误输出
- 复现步骤

## 执行步骤
1. 运行 `debug-radar` 进行结构化分析：症状、阶段、证据、假设、文件。
2. 若为 Qt/QML/CMake/启动相关问题，运行 `qt-cmake-qml-debug` 做 Huayan 针对性检查。
3. 合并分析并提出修复方案。

## 输出
症状、阶段、证据、根因假设、相关文件（含 resources.qrc 和 CMakeLists.txt）、修复方案、验证步骤。

## 禁止
- 不得删除日志、断言或错误处理掩盖问题。
- 不得未识别根因即修复。
