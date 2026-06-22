# Atomic Task、Local Validation 与 Branch Cleanup 规范

> Status: canonical
> Scope: Huayan AI Project OS

本文件固化 Project Owner 最新裁决：在 Huayan 未定版开源前，不依赖 GitHub Actions 作为硬门禁；AI 执行必须以原子任务、本地构建验证和合并后源分支删除为核心规则。

## 1. 项目上位定义

详见 `AGENTS.md` §「项目定义」。

## 2. Atomic Task Gate

AI 领取 Issue 前必须先判断任务类型：

- Epic：只描述方向，不允许直接开发。
- Parent Task：承接链路，不允许直接开发，除非 Project Owner / Project Owner 代理明确指定。
- Atomic Task：一个 PR 可完成，可以领取。
- needs-splitting：粒度过大，必须先拆分。

Atomic Task 必须满足：

- 一个目标。
- 一个主模块或明确文件组。
- 前置依赖明确；无依赖写 `none`。
- 一个 PR 可完成。
- 明确不做范围。
- 有本地验证命令或人工 checklist。
- 有完成口径。
- 不跨模型、Runtime、UI、协议、部署多个层级。

不满足时，AI 必须回写 `needs-splitting`，不得猜测或扩大范围。

### Batch Task vs Atomic Task 命名规则

- **Atomic Task**（原子任务）：单一目标、单一主模块或明确文件组、一个 PR 可完成、可独立验收。
- **Batch Task**（批量任务）：包含多个明确 Atomic Items 的有界集合。必须列出 item 清单、执行顺序、并行约束、共同不做范围、每个 item 的完成口径。
- **命名约束**：如果只包含一个可执行 item，必须命名为 Atomic Task，不得叫 Batch Task。Batch Task 名称不得作为 worker 扩大 scope 的理由。
- **完成定义**：Batch Task 的每个 item 仍须按 Huayan completed 定义处理：PR merged-main + source branch deleted + result written back。

## 3. 本地验证优先

详见 `docs/05-ai-project-os/ai-development-standard.md` §13。

## 4. PR 合并规则

PR 合并前必须至少具备：

- 范围与不做范围清楚。
- 无未解决 review thread。
- 无已知真实代码缺陷。
- 本地验证结果已回写。
- 如 Actions 失败，失败类型已分类。
- Project Owner / Project Owner 代理已给出合并裁决。

当前阶段不得因为私有仓库 Actions 额度问题无限阻塞治理文档、规则、规划或本地已验证的代码 PR。

## 5. 源分支删除必选规则

PR merged-main 后，源分支必须删除。详见 `.agents/rules/git-review-rules.md` §「合并后」。

这是 AI 开发规范必选项，用于防止分支满天飞。

### 5.1 执行规则

1. PO / Project Owner 代理合并 PR 后，必须立即删除源分支。
2. 如果 PO / Project Owner 代理没有删除权限，必须立即创建 branch-cleanup Atomic Task。
3. branch-cleanup 任务必须写明：PR 编号、源分支名、merge commit、删除责任人、完成时限。
4. Issue 不得标记 completed，除非 PR 已 merged-main 且源分支已删除。
5. 原则上不允许保留已合并源分支；确需保留时必须由 Project Owner 写明例外原因和清理日期。

### 5.2 适用场景

- PR 已 merged-main，但 head branch 仍存在。
- PR 已 closed 且不再合并，源分支未清理。
- 合并者没有权限删除源分支。
- 自动删除 head branch 未开启或未生效。
- 需要批量清理已 merged-main 或已关闭 PR 的历史分支。

### 5.3 分支分类

| 类型 | 说明 | 允许删除 |
|------|------|----------|
| merged-main source branch | PR 已合并到 main 的源分支 | 合并即可删除 |
| closed-unmerged abandoned branch | PR 已关闭且不再合并的源分支 | 确认不再推进后删除 |
| stale open branch | 长期无活动、无对应 open PR 的分支 | 需人工确认后删除 |

### 5.4 删除安全检查

```bash
# 拉取最新远程分支列表
git fetch --prune origin

# 逐项查 PR 状态
gh pr list --head <BRANCH> --state all --json number,state,mergedAt

# 确认后删除
git push origin --delete <BRANCH_NAME>

# 删除后复核
git ls-remote --heads origin <BRANCH_NAME>
```

### 5.5 回写格式

在关联 Issue 或 PR 下回写：

```markdown
## Branch Cleanup Result
- 分支：<branch-name>
- 分类：merged-main / closed-unmerged / stale-open
- PR 状态：MERGED / CLOSED / OPEN / no-PR
- 删除结果：deleted / already-gone / blocked（原因）
- 复核：git ls-remote → no output
```

### 5.6 批量清理规则

| 分类 | 批量条件 |
|------|----------|
| merged-main | 每个分支有 PR 且 state=MERGED |
| closed-unmerged | 每个分支有 PR 且 state=CLOSED merged=no |
| stale open | 禁止批量删除，每项单独确认 |

### 5.7 禁止事项

- 不得删除 main。
- 不得删除仍有 open PR 使用的分支。
- 不得删除 Project Owner 明确批准保留的长期分支。
- 不得对 stale open（无 PR）分支执行批量删除。
- 不得把 branch cleanup 和业务代码修改混在同一个任务里。
- 不得在确认 PR 状态前执行删除。

## 6. Branch Cleanup Task 模板

```markdown
## Branch Cleanup Task

- Source PR：#<number>
- Source branch：<branch-name>
- Merge commit：<sha>
- Required action：delete source branch
- Reason：PR merged-main; source branch cleanup is mandatory
- Completion：branch deleted and result written back to source PR / Issue
```

## 7. 职责边界

Project Owner / Project Owner 代理：

- 负责合并裁决。
- 负责触发或创建源分支清理任务。
- 负责判断 Actions 失败是否可被本地验证替代。

AI 执行者：

- 只领取 Atomic Task。
- 必须提供本地验证结果。
- 合并后如被指派 branch-cleanup，必须删除源分支并回写结果。

DeepSeek TUI：

- 不跟随代理即时工作流。
- 按项目规划和被确认的 Atomic Task 脚踏实地落地。
- 不得直接领取 Epic / Parent / Roadmap / 发布门槛任务。

## 8. 完成定义

详见 `AGENTS.md` §「完成定义」。


## 9. PR 范围门禁

### 变更文件自检

Worker 在 PR ready-for-review 前必须执行以下文件范围检查：

```bash
git diff origin/main...HEAD --name-only
```

以 GitHub PR 页面的 `Files changed` 为准，不只看本地 git diff。

### allowed changed files

PR 的变更文件必须与 Issue scope 一致。超出范围的文件必须移除。

### forbidden changed files

功能类 PR 禁止修改以下文件。治理或规范任务需 Issue 明确授权：

- `AGENTS.md`
- `docs/05-ai-project-os/`
- `docs/01-product/business-architecture.md`、`docs/03-architecture/technical-architecture.md`、`docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`
- 任何 workflow 文件（`.github/workflows/*.yml`）
- 任何业务代码 `runtime/`、`designer/`、`shared/core/` 不可作为治理类任务范围

### 批次内按 merge 顺序 rebase

批次任务中，每个 PR 应在前面 PR 合并后 rebase latest main 再请求复核。等待中的 PR 应在依赖 PR 合并后 rebase 以消除已合入 diff。

### PR body 验证口径一致

- PR body 验证结果必须与实际执行结果一致（如 ctest 实际通过/失败数）。
- 不得写 `8/8 passed` 而实际只有 `7/8`。
- 失败测试必须说明原因、是否为 pre-existing、后续追踪 Issue。

### docs/code 并行但 PR 范围隔离

- docs 治理 PR 和 code 功能 PR 可以并行执行，但 PR 本身必须范围隔离。
- code PR 不能混入 docs 治理变更（如旧目录状态头修改）。
- docs PR 不能修改业务代码。