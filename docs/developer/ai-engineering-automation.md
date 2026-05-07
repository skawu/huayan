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
| New Chat Handoff | `docs/developer/new-chat-handoff.md` | 新 AI 接手入口 |
| Merge Gate | `docs/developer/pr-merge-gate.md` | PR 验收标准 |

## 3. Project State Sync

Workflow 触发方式：

- workflow_dispatch
- schedule

脚本读取：

- latest main
- open PR
- open Issue
- workflow status
- stale PR
- stale Issue

输出：

- Markdown summary
- GitHub Actions summary
- artifact

## 4. GitHub 是事实源

以下状态必须来自 GitHub：

| 信息 | 来源 |
|---|---|
| open PR | GitHub API / gh |
| open Issue | GitHub API / gh |
| CI 状态 | GitHub Actions |
| latest main | Git commit |
| mergeable 状态 | GitHub PR metadata |

`current-state.md` 是项目状态摘要，不是唯一事实源。

## 5. 新 AI 接手流程

新聊天窗口或新 AI：

1. 读取 `docs/developer/new-chat-handoff.md`
2. 读取 `docs/project-brain/current-state.md`
3. 读取最新 project-state summary
4. 检查 open PR / Issue
5. 检查当前 Epic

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
- Merge decision:
- Reason:
```

## 8. stale 规则

| 类型 | 条件 | 建议 |
|---|---|---|
| stale PR | >14 天无更新 | close / rebase / split |
| stale Issue | >30 天无更新 | duplicate / rewrite / close |
| mergeable=false | 长期未处理 | rebase review |

## 9. 自动化边界

当前系统只负责：

- 项目状态同步
- 摘要生成
- stale 建议
- review 模板
- 执行上下文建立

不会改变 Qt/QML 主线与模型驱动路线。
