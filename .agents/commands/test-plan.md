# 测试计划命令（test-plan）

## 调用 Skill

- `spec-aligner` 技能（范围理解）
- `debug-radar` 技能（修复验证）
- `code-review` 技能（验证部分）

## 输入

- 源 Issue
- 变更文件列表
- 构建和测试命令

## 执行步骤

1. 运行 `spec-aligner` 确定测试范围和验收标准。
2. 将每个变更映射到验证方法：单元测试、CTest、smoke、人工检查。
3. 包含资源检查：QML 变更→resources.qrc，C++ 变更→CMakeLists.txt。
4. 列出确切的测试命令。

## 输出

| 变更 | 测试方法 | 命令 | 预期结果 |
|------|---------|------|---------|
### 资源检查
- resources.qrc: 通过 / 需更新
- CMakeLists.txt: 通过 / 需更新

## 禁止

- 不提无法本地运行的测试。
- 不提超出 PR 范围的测试。
