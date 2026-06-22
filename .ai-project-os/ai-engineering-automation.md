# Huayan AI Engineering Automation

## 1. 目标

降低 AI 接手项目时对历史聊天上下文的依赖。GitHub 是事实源。

## 2. 自动化组件

| 模块 | 文件 | 作用 |
|------|------|------|
| Workflow | `.github/workflows/project-state-sync.yml` | 定时或手动生成项目状态摘要 |
| State Sync | `tools/project/Sync-ProjectState.ps1` | 读取 GitHub 状态并输出 Markdown 摘要 |
| Project Brain | `docs/project-brain/current-state.md` | 当前项目状态入口 |
| New Chat Handoff | `docs/05-ai-project-os/new-chat-handoff.md` | 新 AI 接手入口 |

## 3. 状态同步范围

State Sync 读取：latest main、open PR、open Issue、workflow status、remote branches、stale/ orphan branches。输出 Markdown summary 与 Branch Lifecycle Summary。

## 4. 分支生命周期

- PR 合并后删除对应远程分支，不长期残留 feature/fix/docs/test/release 分支。
- 删除前确认：无 open PR、无未合并提交、无活跃用途。
- State Sync 应输出远程分支列表、已合并未删除分支、长期未更新分支及处理建议。

## 5. stale 规则

| 类型 | 条件 | 建议 |
|------|------|------|
| stale PR | >14 天无更新 | close / rebase / split |
| stale Issue | >30 天无更新 | duplicate / rewrite / close |
| stale branch | >30 天无更新 | delete / manual review |

## 6. 自动化路线

V1 当前：状态汇总、PR Batch Review 格式、Branch Lifecycle、handoff 入口。
V2 后续：自动更新 current-state、Issue 去重建议、Epic 进度。
V3 远期：自动关闭 Issue/删除分支/合并 PR。
V2/V3 不等同于 V1 必须实现；V1.1.0.0 主线优先恢复产品开发。

## 7. 自动化边界

当前系统只负责状态同步、摘要生成、stale 建议、branch lifecycle 建议、review 模板和执行上下文建立。不会改变 Qt/QML 主线与模型驱动路线。

## 8. Governance Engine（治理引擎）

治理引擎对 Issue、PR、分支、CI、文档和审计记录进行 dry-run 检查：merged-main 口径、PR Batch Review、Issue 重复、Branch Lifecycle、CI 分类、GUI 验收、current-state 同步、文档编码。V1 只输出报告和 Action Plan，不自动执行写操作。

## 9. Action Dispatcher（写操作分发）

任何创建 Issue/PR、更新文件、评论、标签、关闭 Issue、合并 PR 等动作必须先进 Action Plan 由用户确认。读取和审计可直接执行，写操作必须列出清单，执行后回写状态。不允许绕过 Action Plan 直接修改 main。
