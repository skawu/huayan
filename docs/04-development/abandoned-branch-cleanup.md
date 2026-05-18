# 废弃源分支清理规则

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-18

## 分支分类

| 类型 | 说明 | 清理时机 |
|------|------|----------|
| merged-main 源分支 | PR 已合并到 main 的源分支 | PR 合并后立即删除 |
| closed-unmerged 废弃分支 | PR 已关闭且不再合并的源分支 | PR 关闭后立即删除 |
| stale open 分支 | 长期无活动、无对应 open PR 的分支 | 人工确认后删除 |

## 清理流程

1. 确认 PR 状态：merged-main / closed-unmerged
2. 删除远程源分支：`git push origin --delete <branch-name>`
3. 回写源 Issue 或 #236：`branch-cleanup-done`
4. 如分支已被 GitHub 自动删除，标记为 `already-gone`

## 批量清理命令

```bash
# 检查所有远程分支
git fetch --prune origin
git branch -r

# 检查 merged 但 branch 仍存在的 PR
for b in $(git branch -r | grep -v origin/HEAD | grep -v origin/main); do
  gh pr view "${b#origin/}" --json state,mergedAt --jq "\"$b state=\(.state) merged=\(.mergedAt // \"no\")\""
done

# 删除确认的废弃分支
git push origin --delete <branch1> <branch2>
```
