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
- 合并者没有权限删除源分支。
- 自动删除 head branch 未开启或未生效。
- 需要批量清理已 merged-main 的历史分支。

## 3. 分支分类

| 类型 | 说明 | 检查条件 | 允许删除 | 禁止删除 |
|------|------|----------|----------|----------|
| merged-main source branch | PR 已合并到 main 的源分支 | `gh pr view <b> --json state --jq '.state'` → MERGED | ✅ 合并即可删除 | PR 未合并、仍有 open PR 使用 |
| closed-unmerged abandoned branch | PR 已关闭且不再合并的源分支 | `gh pr view <b> --json state,mergedAt --jq '"\(.state) merged=\(.mergedAt)"'` → CLOSED merged=no | ✅ 确认不再推进后删除 | PR 仍 open、PO 明确保留、可能重新打开 |
| stale open branch | 长期无活动、无对应 open PR 的分支 | `git log --oneline -1 origin/<b>` + `gh pr list --head <b>` → 无结果 | ⚠️ 需人工确认后删除 | 无 PR 分支不可自动批量删除，需逐一核查在对应 Issue 回写删除理由 |

## 4. 逐项回写格式

每项清理必须在对应 Issue 或 #236 回写：

```text
分支：<branch-name>
PR：#<number>
状态：MERGED / CLOSED / OPEN
merged-at：<date> / no
open-pr：<number> / none
删除结果：deleted / already-gone / blocked（原因）
```

## 5. 命令示例（安全优先）

```bash
# 1. 拉取最新远程分支列表
git fetch --prune origin

# 2. 列出所有非 main 分支
git branch -r | grep -v "origin/HEAD\|origin/main"

# 3. 逐项检查分支 PR 状态
for b in $(git branch -r | grep -v "origin/HEAD\|origin/main"); do
  BRANCH="${b#origin/}"
  echo "=== $BRANCH ==="
  gh pr list --repo skawu/huayan --head "$BRANCH" --state all \
    --json number,state,mergedAt --jq \
    'if length==0 then "no PR found" else .[] | "PR #\(.number) \(.state) merged=\(.mergedAt // \"no\")" end'
done

# 4. 确认后删除（merged 或 closed 无 open PR 的分支）
git push origin --delete <branch-name>
```

## 6. 禁止事项

- 不得删除 `main`。
- 不得删除未 merged-main 的分支（除 closed-unmerged 且确认不再合并）。
- 不得删除仍有 open PR 使用的分支。
- 不得删除 Project Owner 明确批准保留的长期分支。
- 不得无 PR 分支（stale open）自动批量删除，每项需单独确认。
- 不得把 branch cleanup 和业务代码修改混在同一个任务里。
- 不得在确认 PR 状态前执行删除。

## 4. 执行前检查

```bash
gh pr view <PR_NUMBER> --repo skawu/huayan --json number,state,merged,headRefName,baseRefName,mergeCommit

gh pr list --repo skawu/huayan --head <BRANCH_NAME> --state open

git ls-remote --heads origin <BRANCH_NAME>
```

必须确认：

- PR state 为 closed。
- merged 为 true。
- baseRefName 为 main。
- headRefName 不是 main。
- 没有 open PR 继续使用该 branch。

## 5. 删除命令

优先使用 GitHub CLI：

```bash
gh api \
  -X DELETE \
  repos/skawu/huayan/git/refs/heads/<BRANCH_NAME>
```

或使用 git：

```bash
git push origin --delete <BRANCH_NAME>
```

## 6. 删除后复核

```bash
git ls-remote --heads origin <BRANCH_NAME>
```

如果无输出，表示远程分支已删除。

## 7. 回写格式

在关联 Issue 或 PR 下回写：

```markdown
## Branch Cleanup Result

- PR: #<number>
- source branch: <branch>
- merged-main: yes
- open PR using branch: no
- deletion result: deleted / already-missing / blocked
- verification: `git ls-remote --heads origin <branch>` no output
- Issue completion status: completed / pending
```

## 8. 无权限时处理

如果当前执行者无法删除分支，必须创建或领取 branch-cleanup Atomic Task，并写明：

- 待清理 PR。
- 待清理 branch。
- merged-main 证据。
- 无法删除原因。
- 需要具备权限的执行者。

## 9. 批量清理规则

批量清理只能处理已 merged-main 的源分支。每个分支必须有对应 PR 证据。执行结果必须逐项回写，不能只写“已批量清理”。
