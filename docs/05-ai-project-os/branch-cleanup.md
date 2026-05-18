# Branch Cleanup 执行说明

> Status: canonical
> Scope: PR merged-main 后的源分支删除与回写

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

## 3. 禁止事项

- 不得删除 `main`。
- 不得删除未 merged-main 的分支。
- 不得删除仍有 open PR 使用的分支。
- 不得删除 Project Owner 明确批准保留的长期分支。
- 不得把 branch cleanup 和业务代码修改混在同一个任务里。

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
