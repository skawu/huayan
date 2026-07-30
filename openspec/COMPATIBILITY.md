# OpenSpec 与 .agents/ 兼容说明

> Status: tool-adapter-noncanonical
> Last updated: 2026-07-30

## 事实源边界

OpenSpec 是提案与变更流程的工具适配层，不是 Huayan 产品、架构、开发或治理事实源。正式事实只由以下位置承载：

- 产品、架构、开发、安全、发布与用户事实：`docs/zh-CN/`
- AI 执行与治理规则：根 `AGENTS.md` 与 `.agents/`
- 机器可验证事实：schema、代码、构建配置与测试

`openspec/specs/` 只允许保留不复制中央事实的组件专属规格。中央产品、架构或治理影子规格不得回流。

## 目录关系

| 目录 | 角色 | 规范源 |
|---|---|---|
| `.agents/skills/` | Huayan 项目 Skill 规范源 | Yes（唯一规范源） |
| `.opencode/commands/` | OpenSpec 生成的命令兼容层 | No |
| `.opencode/skills/` | OpenSpec 生成的 Skill 兼容层 | No |
| `openspec/specs/` | 组件专属 OpenSpec 适配输入 | No |

## 兼容策略

- `.agents/skills/` 是 Huayan AI Agent 能力的唯一规范源。
- `.opencode/commands/` 保留为 OpenSpec 命令兼容层。
- `.opencode/skills/` 不得覆盖 `.agents/skills/`。
- OpenSpec 内容与正式事实冲突时，以正式事实源和机器事实为准。

## 验证记录

- 2026-05-28：openspec init/update 未改变 `.agents/` 规范源。
- 2026-07-30：阶段 F6 移除重复中央影子规格，仅保留组件专属规格与活动变更包。
