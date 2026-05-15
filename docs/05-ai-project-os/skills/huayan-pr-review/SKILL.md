# Huayan PR Review Skill

## Description

Huayan PR 审查规则。deepseek-tui / 本地 AI Worker 在审查 PR 时，必须检查 PR 是否符合 Issue 目标、Huayan AI 项目规范、Owner Gate、DoD Gate 和不可漂移原则。

## Required Inputs

审查前必须读取：

- PR 标题与描述。
- PR 关联 Issue。
- PR 标签。
- PR diff / changed files。
- PR 评论与 Review 评论。
- CI 状态与失败日志摘要。

## Review Checklist

必须检查：

```text
关联 Issue：是否存在，是否正确。
变更范围：是否与 Issue 范围一致。
不做范围：是否被违反。
业务代码：是否修改 Qt / QML / C++ / CMake。
构建验证：是否说明执行命令和结果。
Designer 影响：是否明确。
Runtime 影响：是否明确。
V1.0.0.0 影响：是否明确。
Owner Gate：是否触发。
DoD Gate：是否满足。
merged-main：是否仍未完成。
```

## Risk Levels

- `low`：文档、模板、注释、小脚本，且不影响业务代码。
- `medium`：测试、构建脚本、QML 小范围调整。
- `high`：Runtime / Designer 主路径、workflow 权限、secret、发布流程、schema、协议适配。

`high` 必须触发 Owner Gate。

## Required Output

审查输出必须回写 PR 评论，包含：

```text
审查结论：通过 / 需修改 / Owner Gate
风险等级：
阻塞项：
建议项：
验证缺口：
下一步：
```

聊天只同步状态、对象、下一步。

## Forbidden

- 不得在未读 diff 的情况下给出通过结论。
- 不得忽略 Owner Gate。
- 不得因为 CI 未运行就默认通过。
- 不得把聊天总结作为 PR 审查记录。
- 不得自动 approve 高风险 PR。
- 不得自动 merge。