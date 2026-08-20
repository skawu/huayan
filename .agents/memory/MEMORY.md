# Huayan 跨 Agent 共享摘要

> 作用：极短导航与少量未被正式 Rule/文档承接的稳定协作偏好。  
> 权威边界、写入规则和失效机制见 `.agents/memory/README.md`。  
> 最后复审：2026-08-20；硬上限：150 行。

## 必读上位入口

- 项目身份、Authority、Route、Preflight、验证和 DoD：`AGENTS.md`
- Agent 资产与生命周期：`.agents/registry.json`、`.agents/README.md`
- Git、安全和测试红线：`.agents/rules/security-rules.md`、`.agents/rules/git-review-rules.md`
- 自主连续执行：`.agents/rules/autonomous-execution.md`
- 跨 AI 显式任务派发：`.agents/rules/ai-collaboration.md`
- 构建与测试入口：`docs/zh-CN/07-开发指南/统一构建使用指南.md`、根 `build.cmd`（Windows `build.cmd`；Linux/macOS `./build.cmd`）
- 服务目录与成熟度：`docs/zh-CN/04-系统架构/ADR/ADR-HY-007-服务能力与成熟度目录.md`
- 动态任务、缺陷、Gate、验证和 PR 状态：当前 GitHub Issue / Pull Request

## memory 内保留的独有偏好

- PR 审查面向用户时优先给出 6 要点快速摘要：关联、做了什么、改动面、红线自检、验证、建议。完整 finding 和证据仍写入 GitHub PR。
- 工作区收尾纪律：任务完成 ≠ 仅 commit+push；收尾须 `git status` 干净、临时文件全清、交付报告附状态摘要；工作目录即当前仓库，本地临时内容用完即清（即使被 gitignore 忽略）；禁 `git add .`/`-A`/`clean`。来源：#1275 PO 复核后用户质询裁决（2026-08-06）。

详细来源与唯一归属见 `index.md` 和 `topics/user-preferences.md`。

## 主题导航

| 文件 | 作用 |
|---|---|
| `topics/user-preferences.md` | 独有协作偏好与制度入口指针 |
| `topics/env-build.md` | 当前正式构建入口导航，不保存个人路径或时点结果 |
| `topics/architecture.md` | 正式架构/机器事实导航，不保存第二份架构正文 |
| `topics/known-defects.md` | GitHub 缺陷入口规则，不维护永久“非回归”清单 |
| `topics/tooling-traps.md` | Adapter/Skill 导航，不保存具体 Agent 或本机陷阱 |

本目录不保存当前分支、进行中任务、CI 状态、固定本机工具链、代理、凭据、一次性测试计数或历史故障结论。
