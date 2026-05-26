# Git 和 Review 规则

## 分支

- 每个 PR 必须有独立分支。
- 分支命名：`codex/<简短描述>-<Issue编号>`。
- 禁止直接推送 `main`。

## PR 标准

- 每个 PR 必须引用源 Issue。
- PR body 必须包含：范围、不做范围、变更文件、验证证据。
- 禁止自动合并。所有合并需要 PO agent 或 Owner 审批。

## 审查

- 审查覆盖：需求匹配、无关变更、测试、文档、安全、Qt/QML/CMake 合规、许可证。
- 审查者只做输出的审查者，不合并或关闭 PR。

## 合并后

- 合并后立即删除源分支。
- 若合并者无删除权限，必须创建或领取 branch-cleanup Atomic Task。

## CI 分类

GitHub Actions 失败必须分类为：`quota-limited`、`ci-baseline-failure`、`environment-failure` 或 `code-failure`。只有 `code-failure` 可直接阻止合并。
