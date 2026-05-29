# OpenSpec 与 .agents/ 兼容说明

> Status: canonical
> Last updated: 2026-05-28

## 目录关系

| 目录 | 角色 | 规范源 |
|------|------|--------|
| `.agents/skills/` | Huayan 项目 Skill 规范源 | Yes（唯一规范源） |
| `.opencode/commands/` | OpenSpec 生成的命令兼容层 | No |
| `.opencode/skills/` | OpenSpec 生成的 Skill 兼容层 | No |

## 兼容策略

- `.agents/skills/` 是 Huayan AI Agent 能力的唯一规范源。
- `.opencode/commands/` 包含 OpenSpec 命令（opsx-propose、opsx-explore、opsx-apply、opsx-archive），保留为 OpenSpec 兼容层。
- `.opencode/skills/` 内容不覆盖 `.agents/skills/`。
- 两者不存在冲突。

## 验证记录

- 2026-05-28: openspec init 后 .agents/skills/ 23 个目录完整
- 2026-05-28: openspec update 后 .agents/README.md 未受影响
