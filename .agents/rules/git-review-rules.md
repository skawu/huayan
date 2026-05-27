# Git 与审查规则

## 分支

- 每个 PR 使用独立分支。
- 禁止直接推送 `main`。
- 分支命名前缀（参考 `ai-development-standard.md` Section 11）：

| 类型 | 前缀 |
|------|------|
| 新功能 | `feature/` |
| 修复 | `fix/` |
| 文档 | `docs/` |
| 测试 | `test/` |
| 构建 | `build/` |
| 普通维护 | `chore/` |

- 分支必须关联 Issue，建议格式：`<前缀>/<简短描述>-<Issue编号>`。

## PR 标准

- 每个 PR 必须关联其源 Issue。
- PR body 必须包含：范围、不做范围、变更文件、验证证据。
- 禁止自动合并。所有合并需 PO 代理或 Owner 批准。

## 审查

- 审查覆盖：需求匹配、无关变更、测试、文档、安全、Qt/QML/CMake 合规、许可证。
- 审查者只能提意见，不得合并或关闭 PR。

## 合并后

- 源分支必须在合并后立即删除。
- 如果合并者无法删除，必须创建或领取 branch-cleanup Atomic Task。

## CI 分类

GitHub Actions 失败必须分类为：`quota-limited`（额度不足）、`ci-baseline-failure`（CI 基线问题）、`environment-failure`（环境问题）或 `code-failure`（真实代码问题）。仅 `code-failure` 直接阻止合并。
