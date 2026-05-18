# Branch Cleanup 执行说明

> Status: canonical
> Scope: 源分支删除与回写（含 merged-main / closed-unmerged / stale open）

## 1. 目标

Huayan 的 Issue 完成口径为：

```text
Issue completed = PR merged-main + source branch deleted + result written back
```

PR 合并后必须删除源分支。缺少源分支删除，不得声明 Issue completed。

## 2. 适用场景

- PR 已 merged-main，但 head branch 仍存在。
- PR 已 closed 且不再合并，源分支未清理。
- 合并者没有权限删除源分支。
- 自动删除 head branch 未开启或未生效。
- 需要批量清理已 merged-main 或已关闭 PR 的历史分支。

## 3. 分支分类

| 类型 | 说明 | 检查条件 | 允许删除 | 禁止删除 |
|------|------|----------|----------|----------|
| merged-main source branch | PR 已合并到 main 的源分支 | `gh pr list --head <b> --state all` → state=MERGED | ✅ 合并即可删除 | PR 未合并、仍有 open PR 使用 |
| closed-unmerged abandoned branch | PR 已关闭且不再合并的源分支 | `gh pr list --head <b> --state all` → state=CLOSED merged=no | ✅ 确认不再推进后删除 | PR 仍 open、PO 明确保留、可能重新打开 |
| stale open branch | 长期无活动、无对应 open PR 的分支 | `gh pr list --head <b>` → 无结果 | ⚠️ 需人工确认后删除 | 无 PR 分支不可自动批量删除，需逐一核查并回写删除理由 |

## 4. 检查命令（安全优先）

```bash
# 1. 拉取最新远程分支列表
git fetch --prune origin

# 2. 列出所有非 main 分支
git branch -r | grep -v "origin/HEAD\|origin/main"

# 3. 逐项按 branch 名查 PR 状态（不是按 PR number）
for b in $(git branch -r | grep -v "origin/HEAD\|origin/main"); do
  BRANCH="${b#origin/}"
  echo "=== $BRANCH ==="
  gh pr list --repo skawu/huayan --head "$BRANCH" --state all \
    --json number,state,mergedAt --jq \
    'if length==0 then "no PR found" else .[] | "PR #\(.number) \(.state) merged=\(.mergedAt // \"no\")" end'
done

# 4. 确认后删除
git push origin --delete <branch-name>
```

## 5. 删除命令

```bash
git push origin --delete <BRANCH_NAME>
```

## 6. 删除后复核

```bash
git ls-remote --heads origin <BRANCH_NAME>
```

如果无输出，表示远程分支已删除。

## 7. 回写格式（统一覆盖三类）

在关联 Issue 或 PR 下回写：

```markdown
## Branch Cleanup Result

- 分支：<branch-name>
- 分类：merged-main / closed-unmerged / stale-open
- PR 状态：MERGED / CLOSED / OPEN / no-PR
- merged-at：<date> / no
- 删除结果：deleted / already-gone / blocked（原因）
- 复核：`git ls-remote --heads origin <branch>` → no output
```

## 8. 无权限时处理

如果当前执行者无法删除分支，必须创建或领取 branch-cleanup Atomic Task，并写明：

- 待清理 PR。
- 待清理 branch。
- merged-main 或 closed-unmerged 证据。
- 无法删除原因。
- 需要具备权限的执行者。

## 9. 批量清理规则

批量清理支持以下三类分支：

| 分类 | 批量条件 |
|------|----------|
| merged-main | 每个分支有 PR 且 state=MERGED |
| closed-unmerged | 每个分支有 PR 且 state=CLOSED merged=no |
| stale open | 禁止批量删除，每项单独确认 |

执行结果必须逐项回写分类、PR 状态和删除结果，不能只写"已批量清理"。

## 10. 禁止事项

- 不得删除 `main`。
- 不得删除仍有 open PR 使用的分支。
- 不得删除 Project Owner 明确批准保留的长期分支。
- 不得对 stale open（无 PR）分支执行批量删除，每项需单独确认。
- 不得把 branch cleanup 和业务代码修改混在同一个任务里。
- 不得在确认 PR 状态前执行删除。
