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

详见 `AGENTS.md` §「PR / 复核规范」。

## 审查

- 审查覆盖：需求匹配、无关变更、测试、文档、安全、Qt/QML/CMake 合规、许可证。
- 审查者只能提意见，不得合并或关闭 PR。

## 合并后

详见 `AGENTS.md` §「完成定义」。

## CI 分类

详见 `docs/05-ai-project-os/ai-development-standard.md` §13。
