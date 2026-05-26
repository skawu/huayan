# review（审查命令）

## 调用技能
- `code-review`
- `security-buddy`

## 输入
- PR diff 或分支名称
- 源 Issue 编号

## 执行步骤
1. 运行 `code-review` 检查范围、测试、文档、Qt/QML/CMake 合规、PR 卫生。
2. 运行 `security-buddy` 扫描机密、许可证风险、注入漏洞。
3. 合并为一份综合报告。

## 输出

综合 markdown 报告：需求检查、无关变更、测试覆盖、文档、安全、Qt/QML/CMake 合规、许可证、PR 卫生、总体裁决。

## 禁止
- 不得合并或批准 — 仅报告。
- 不得在审查中修改代码。
