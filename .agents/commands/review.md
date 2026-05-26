# 审查命令（review）

## 调用 Skill

- `code-review` 技能
- `security-buddy` 技能

## 输入

- PR diff 或分支名
- 源 Issue 编号

## 执行步骤

1. 运行 `code-review` 检查范围、测试、文档、Qt/QML/CMake 合规、PR 卫生。
2. 运行 `security-buddy` 扫描密钥、许可证风险、注入漏洞。
3. 合并两个报告为一份综合报告。

## 输出

综合 markdown 报告包含：需求匹配、无关变更、测试覆盖、文档同步、安全、Qt/QML/CMake、许可证、PR 卫生、整体裁决。

## 禁止

- 不合并或批准 — 仅报告发现。
- 审查期间不修改代码。
