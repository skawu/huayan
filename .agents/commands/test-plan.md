# test-plan（测试计划命令）

## 调用技能
- `spec-aligner`（范围理解）
- `debug-radar`（修复验证）
- `code-review`（验证章节）

## 输入
- 源 Issue
- 变更文件清单
- 构建和测试命令

## 执行步骤
1. 运行 `spec-aligner` 定义测试范围和验收标准。
2. 将每个变更映射到验证方式：单元测试、CTest、smoke 测试、人工检查。
3. 包含资源检查：QML 变更检查 `resources.qrc`，C++ 变更检查 `CMakeLists.txt`。
4. 列出确切的测试命令。

## 输出
| 变更 | 验证方式 | 命令 | 预期结果 |
|------|----------|------|----------|
### 资源检查
- resources.qrc：正常 / 需更新
- CMakeLists.txt：正常 / 需更新

## 禁止
- 不得建议无法在本地运行的测试。
- 不得提出超出 PR 范围的测试。
