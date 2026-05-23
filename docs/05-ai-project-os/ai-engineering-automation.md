# Huayan AI Engineering Automation

## 1. 目标

Huayan 当前项目系统由以下部分组成：

- GitHub Repository
- Project Brain
- Project Operating System
- GitHub Actions
- CI/CD
- Project State Sync

目标是降低 AI 接手项目时对历史聊天上下文的依赖。

GitHub 是事实源。

## 2. 自动化组件

| 模块 | 文件 | 作用 |
|---|---|---|
| Workflow | `.github/workflows/project-state-sync.yml` | 定时或手动生成项目状态摘要 |
| State Sync | `tools/project/Sync-ProjectState.ps1` | 读取 GitHub 状态并输出 Markdown 摘要 |
| Project Brain | `docs/project-brain/current-state.md` | 当前项目状态入口 |
| New Chat Handoff | `docs/05-ai-project-os/new-chat-handoff.md` | 新 AI 接手入口 |
| Merge Gate | `docs/04-development/pr-merge-gate.md` | PR 验收标准 |

## 3. Project State Sync

Workflow 触发方式：

- workflow_dispatch
- schedule

脚本读取：

- latest main
- open PR
- open Issue
- workflow status
- remote branches
- stale PR
- stale Issue
- stale branches
- orphan branches

输出：

- Markdown summary
- GitHub Actions summary
- artifact
- Branch Lifecycle Summary

## 4. GitHub 是事实源

以下状态必须来自 GitHub：

| 信息 | 来源 |
|---|---|
| open PR | GitHub API / gh |
| open Issue | GitHub API / gh |
| CI 状态 | GitHub Actions |
| latest main | Git commit |
| mergeable 状态 | GitHub PR metadata |
| remote branches | GitHub branch API |

`current-state.md` 是项目状态摘要，不是唯一事实源。

## 5. 新 AI 接手流程

新聊天窗口或新 AI：

1. 读取 `docs/05-ai-project-os/new-chat-handoff.md`
2. 读取 `docs/project-brain/current-state.md`
3. 读取最新 project-state summary
4. 检查 open PR / Issue
5. 检查 remote branches
6. 检查 stale branches
7. 检查 orphan branches
8. 检查当前 Epic

目标：

- 不需要用户重新说明当前 PR
- 不需要用户重新说明当前目标
- AI 可以快速建立执行上下文

## 6. current-state.md 更新规则

允许：

- AI 辅助生成
- Workflow summary 辅助更新
- merge 后同步更新

必须保持：

- latest main
- 当前 Epic
- open PR 状态
- open Issue 主入口
- 风险状态

## 7. PR Batch Review

PR 批量审查使用固定格式：

```text
- PR:
- Branch:
- Compare main: ahead <n> / behind <n>
- CI conclusion:
- GUI host verification:
- Changed files:
- Epic:
- Branch lifecycle:
- Merge decision:
- Reason:
```

## 8. 分支生命周期治理

必须遵守：

- PR 合并后应删除对应远程分支。
- 不允许长期残留 `feature/`、`fix/`、`docs/`、`test/`、`release/` 分支。
- open PR 对应分支允许保留。
- `main` 永久保留。
- release tag 优先于长期 release 分支。

删除远程分支前必须确认：

- 无 open PR。
- 无未合并提交。
- 无活跃用途。
- 不属于当前 Epic 主线。

Project State Sync 必须输出：

- 当前远程分支列表。
- 已合并但未删除分支。
- 长期未更新分支。
- orphan branches。
- 删除 / 保留 / 人工确认建议。

## 9. stale 规则

| 类型 | 条件 | 建议 |
|---|---|---|
| stale PR | >14 天无更新 | close / rebase / split |
| stale Issue | >30 天无更新 | duplicate / rewrite / close |
| stale branch | >30 天无更新 | delete / manual review |
| mergeable=false | 长期未处理 | rebase review |

## 10. AI Engineering Automation Roadmap

### V1 可用级（当前 PR #74）

- PR / Issue / CI / Epic / Branch 状态汇总。
- PR Batch Review 固定格式。
- Branch Lifecycle Summary。
- new-chat-handoff 接手入口。

### V2 增强级（后续）

等 V1 运行稳定后启动，不在本次 PR 中实现。

V2 范围：

- 自动更新 `current-state.md`。
- 自动生成 Issue 去重建议。
- 自动生成 Epic 进度。
- 自动生成 PR Review 建议。

### V3 高自动化级（长期）

- 自动关闭 Issue。
- 自动删除分支。
- 自动打 label。
- 自动创建 Issue。
- 自动合并 PR。

V2 / V3 是后续路线，不得遗忘；但当前 V1.1.0.0 主线优先恢复产品开发。

## 11. 自动化边界

当前系统只负责：

- 项目状态同步
- 摘要生成
- stale 建议
- branch lifecycle 建议
- review 模板
- 执行上下文建立

不会改变 Qt/QML 主线与模型驱动路线。
