# Huayan Worker Local Branch Hygiene

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-05-22
> Pair: N/A (governance working draft)
> Source Issue: #468

## 1. 背景与目标

本文件用于建立 Huayan worker 本地分支清理与本地工作区卫生的最小可审计基线，避免 worker 被历史本地分支误导而恢复旧任务、误判当前事实源或误删仍有价值的本地工作。

本批只处理本地分支 inventory、判定规则和结果回写，不处理远程 source branch cleanup，不恢复旧任务，不修改业务代码，不处理 `#467` 后续补标签。

## 2. 本地分支不是 GitHub 事实源

Huayan 的任务事实源始终是 GitHub Issue / PR，而不是本地分支。

本地分支只能用于：

- 识别当前 worker 工作区是否存在历史分支堆积；
- 识别哪些分支仍被 worktree、open PR 或当前任务占用；
- 为后续本地安全清理提供 inventory 与证据。

本地分支不得用于：

- 自行恢复旧任务；
- 将本地未清理分支视为“仍应继续执行”的任务依据；
- 跳过 GitHub Issue / PR 直接继续开发；
- 把本地 stale 分支当作当前 `main` 或 canonical 事实源。

## 3. Inventory 字段

本地分支 inventory 至少记录以下字段：

| 字段 | 说明 |
|---|---|
| branch name | 本地分支名 |
| upstream | 上游分支 |
| last commit | 最后提交 |
| ahead/behind main | 相对 `origin/main` 的差异 |
| remote exists | 远程是否存在同名分支 |
| associated Issue/PR | 仅记录可靠可识别的 open PR 或显式 `-<issue>` 后缀 |
| decision | `safe-delete` / `keep` / `unknown` |
| reason | 判断原因 |

## 4. 判定规则

### 4.1 `safe-delete`

只有在以下条件全部满足时，才允许将本地分支判为 `safe-delete`：

1. 当前仓库工作区无未提交更改。
2. 该分支不在任何 worktree 中被检出。
3. 没有 open PR 使用该分支。
4. 相对 `origin/main` 没有唯一提交，也就是不领先 `origin/main`。
5. 不存在未推送且仍有价值的本地提交。

### 4.2 `keep`

以下情况应判为 `keep`：

- 默认分支 `main`；
- 当前批次正在使用的工作分支；
- 被其它 worktree 检出的分支；
- 被 open PR 直接使用的分支。

### 4.3 `unknown`

以下情况不应直接删除，应判为 `unknown`：

- 相对 `origin/main` 仍有唯一提交；
- 有远程同名分支且历史分叉明显；
- 无 upstream 或表现为本地-only 分支；
- 关联旧 Issue / 旧任务，但无法确认是否还有价值；
- 是否已被 `main` 实质覆盖无法仅靠本地命令安全判断。

## 5. 删除前检查命令

删除前应至少执行以下本地检查：

```bash
git status --short
git branch --format="%(refname:short)|%(upstream:short)|%(committerdate:iso8601)|%(objectname:short)|%(subject)"
git branch --merged origin/main
git branch --no-merged origin/main
git rev-list --left-right --count origin/main...<branch>
git log --oneline -n 3 <branch>
```

必要时补充：

- `git worktree list`
- GitHub open PR 检查

## 6. 禁止事项

- 不删除远程分支。
- 不关闭或合并 PR。
- 不关闭 GitHub Issue。
- 不恢复旧任务。
- 不把本地旧分支当作任务事实源。
- 不在无法确认时“先删再说”。

## 7. 回写模板

Issue 回写应至少包含：

- local branch inventory 覆盖范围；
- `safe-delete / keep / unknown` 统计；
- 已执行的本地删除项；
- `unknown` 项和原因；
- 明确说明本批未做远程 branch cleanup。

## 8. 与远程 Branch-Cleanup Task 的区别

远程 branch-cleanup task 处理的是：

- PR 已 merged-main 后的远程 source branch 删除；
- GitHub 上的完成口径收口。

本地 branch hygiene 处理的是：

- worker 自己工作机上的本地分支堆积；
- worktree 占用；
- stale 本地分支误导风险；
- 本地安全删除边界。

两者不是同一件事，不可混做。

## 9. 当前 Inventory 结果

盘点时点：2026-05-22  
覆盖范围：当前仓库本地分支，共 `45` 个。

### 9.1 统计

| 分类 | 数量 |
|---|---|
| `safe-delete` | 0 |
| `keep` | 8 |
| `unknown` | 37 |

### 9.2 结论

- 当前没有满足“明确可安全删除”全部条件的本地分支。
- 已判定 `keep` 的 8 个分支中，7 个被现有 worktree 占用，1 个是默认分支 `main`。
- 其余 37 个分支虽然大多非常陈旧，但仍相对 `origin/main` 保留唯一提交或分叉历史，因此本批保守地全部判为 `unknown`，不执行删除。

### 9.3 已执行删除

本批未执行任何本地分支删除。

原因：

- `safe-delete` 数量为 0；
- 其余分支均存在唯一提交、远程分支、worktree 占用或其它无法仅凭本地证据确认安全删除的情况。

## 10. 当前本地分支 Inventory

| branch name | upstream | last commit | ahead/behind main | remote exists | associated Issue/PR | decision | reason |
|---|---|---|---|---|---|---|---|
| `chore/owner-gate-actionable-wecom-message` | `origin/chore/owner-gate-actionable-wecom-message` | `fc49bc9 chore(governance): improve actionable WeCom owner gate messages` | `1 ahead / 141 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `codex/backup-local-main-before-ai-os-batch` | `none` | `9d63d50 Optimize CI path classification` | `1 ahead / 174 behind` | `no` | `none` | `unknown` | has local-only unique commits or no upstream; needs review |
| `codex/docs-design-migration-462` | `origin/codex/docs-design-migration-462` | `c418b7f docs: finalize legacy design directory transition` | `1 ahead / 8 behind` | `yes` | `Issue #462` | `keep` | checked out in worktree: F:/workspace/scada/codex/huayan-wt-462 |
| `codex/docs-entry-readmes-451` | `origin/codex/docs-entry-readmes-451` | `84b8350 docs: restore ai project os readme body` | `2 ahead / 15 behind` | `yes` | `Issue #451` | `keep` | checked out in worktree: F:/workspace/scada/codex/huayan-wt-451 |
| `codex/docs-inventory-446` | `origin/codex/docs-inventory-446` | `1d157b4 fix(docs): correct phase b inventory facts` | `2 ahead / 24 behind` | `yes` | `Issue #446` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `codex/docs-product-migration-457` | `origin/codex/docs-product-migration-457` | `1c0b196 docs: migrate legacy product docs to archive` | `1 ahead / 14 behind` | `yes` | `Issue #457` | `keep` | checked out in worktree: F:/workspace/scada/codex/huayan-wt-457 |
| `docs/ai-project-os-batch-closeout` | `origin/docs/ai-project-os-batch-closeout` | `ade924c docs(governance): close out AI Project OS governance batch` | `1 ahead / 144 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `docs/data-assets` | `origin/docs/data-assets` | `1d76c40 docs: 同步 README 后的接手入口规则` | `6 ahead / 166 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `docs/design-v1.1-runtime-visual-system-batch-b` | `origin/docs/design-v1.1-runtime-visual-system-batch-b` | `ecafa23 assets: add alarm ack badge svg` | `10 ahead / 173 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `docs/design-v1.1-runtime-visual-system-batch-d` | `origin/docs/design-v1.1-runtime-visual-system-batch-d` | `68a858c assets: add camera link overlay svg` | `8 ahead / 167 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `docs/doc-map-v1` | `origin/docs/doc-map-v1` | `24df9f7 docs(governance): add document inventory map` | `1 ahead / 151 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `docs/document-governance-baseline` | `origin/docs/document-governance-baseline` | `dee688c docs(governance): add canonical project positioning` | `3 ahead / 152 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `docs/document-governance-design-v1` | `origin/docs/document-governance-design-v1` | `b79946a docs(governance): add document governance design baseline` | `2 ahead / 152 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `docs/issue-token-budget-governance-467` | `origin/docs/issue-token-budget-governance-467` | `c00ef34 docs: add issue token budget governance baseline` | `1 ahead / 1 behind` | `yes` | `Issue #467` | `keep` | checked out in worktree: F:/workspace/scada/codex/huayan-wt-467 |
| `docs/public-doc-boundary` | `origin/docs/public-doc-boundary` | `f790783 docs: 增加文档边界规则` | `2 ahead / 162 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `docs/readme-public-boundary` | `origin/docs/readme-public-boundary` | `26cb4dc docs: 优化 GitHub About 推荐口径` | `4 ahead / 156 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `docs/repository-entry-alignment` | `origin/docs/repository-entry-alignment` | `dd72260 docs: 更新根 README 定位与快速体验入口` | `1 ahead / 165 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `docs/role-based-ai-engineering-system` | `origin/docs/role-based-ai-engineering-system` | `4f912e0 docs: 增加 Release Manager 角色说明` | `9 ahead / 169 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `docs/role-conversation-records` | `origin/docs/role-conversation-records` | `1cb103c docs(records): add AI traceability and batch governance` | `5 ahead / 166 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `docs/token-reduction-report-366` | `origin/docs/token-reduction-report-366` | `e30eecc fix(docs): align token report data window` | `4 ahead / 7 behind` | `yes` | `Issue #366` | `keep` | checked out in worktree: F:/workspace/scada/codex/huayan-wt-366 |
| `docs/v1.1-architecture-boundary` | `origin/docs/v1.1-architecture-boundary` | `d0ec2ee docs: add V1.1 architecture boundary documents` | `1 ahead / 215 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `docs/worker-local-branch-hygiene-468` | `origin/main` | `2d274c5 docs: add issue token budget governance` | `0 ahead / 0 behind` | `yes` | `Issue #468` | `keep` | checked out in worktree: F:/workspace/scada/codex/huayan-wt-468 |
| `docs/worker-profiles-skills-baseline-466` | `origin/docs/worker-profiles-skills-baseline-466` | `0c1851d docs: add worker profiles and shared skills baseline` | `1 ahead / 5 behind` | `yes` | `Issue #466` | `keep` | checked out in worktree: F:/workspace/scada/codex/huayan-wt-466 |
| `feature/ai-os-model-v1` | `origin/feature/ai-os-model-v1` | `313c0f4 feat(ai): add AI governance schemas` | `1 ahead / 147 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `feature/ai-os-tools-v1` | `origin/feature/ai-os-tools-v1` | `f178ea7 feat(ai): add AI governance tools skeleton` | `1 ahead / 146 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `feature/ai-os-workflows-v1` | `origin/feature/ai-os-workflows-v1` | `61c9cdc ci(ai): add AI governance workflow skeletons` | `2 ahead / 145 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `feature/ci-performance-docs-assets` | `origin/feature/ci-performance-docs-assets` | `bef735f Optimize CI path classification` | `1 ahead / 171 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `feature/deployment-profile-schema-413` | `origin/feature/deployment-profile-schema-413` | `dd67572 feat(project): add deployment profile schema` | `1 ahead / 38 behind` | `yes` | `Issue #413` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `feature/designer-binding-ui` | `origin/feature/designer-binding-ui` | `a014faf feat(designer): add bindings tab minimal editor` | `1 ahead / 143 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `feature/designer-offline-online-boundary-416` | `origin/feature/designer-offline-online-boundary-416` | `0c11268 docs(designer): 明确 Offline Online 配置边界` | `1 ahead / 38 behind` | `yes` | `Issue #416` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `feature/doc-base-v1` | `origin/feature/doc-base-v1` | `6e76ca0 docs(governance): add docs skeleton and canonical project docs` | `1 ahead / 150 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `feature/docs-handoff-v1` | `origin/feature/docs-handoff-v1` | `45fe9f2 docs(governance): update handoff and archive policy` | `1 ahead / 149 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `feature/governance-os-design-v1` | `origin/feature/governance-os-design-v1` | `a69dc29 docs(ai): add AI Project OS design baseline` | `1 ahead / 148 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `feature/owner-gate-wecom-notify` | `origin/feature/owner-gate-wecom-notify` | `c050845 fix(governance): address owner gate review feedback` | `2 ahead / 142 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `feature/runtime-embedded-backend-boundary-414` | `origin/feature/runtime-embedded-backend-boundary-414` | `2f638f2 docs(runtime): 明确 V0.1 embedded backend 边界` | `1 ahead / 38 behind` | `yes` | `Issue #414` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `feature/tag-value-metadata-stale-415` | `origin/feature/tag-value-metadata-stale-415` | `08426ed fix(runtime): 修复 stale 输入保护与 quality 重载` | `2 ahead / 38 behind` | `yes` | `Issue #415` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `feature/v1.1-batch-b-eventflow-runtime` | `origin/feature/v1.1-batch-b-eventflow-runtime` | `14f6c67 feat(v1.1): close EventFlow runtime loop` | `1 ahead / 163 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `feature/v1.1-designer-binding-action-ui` | `origin/feature/v1.1-designer-binding-action-ui` | `d3322b5 feat(v1.1-batch-b): EventFlow schema + toggleVisible + Batch B/C documentation` | `1 ahead / 161 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `feature/v1.1-model-driven-batch-a` | `origin/feature/v1.1-model-driven-batch-a` | `a70915b fix(runtime): QT_QUICK_CONTROLS_STYLE=Basic to fix Button background crash, fix modelData required property` | `2 ahead / 168 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `fix/ci-ctest-baseline` | `origin/fix/ci-ctest-baseline` | `597a2bc test: strengthen CI default build and CTest baseline` | `1 ahead / 164 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `fix/p0-cmake-install-runtime` | `origin/fix/p0-cmake-install-runtime` | `9114e1b Fix Qt CMake install deployment` | `1 ahead / 173 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `fix/p0-docs-garbled-text-encoding` | `origin/fix/p0-docs-garbled-text-encoding` | `67a98aa fix(docs): avoid encoding check false positives` | `31 ahead / 144 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `governance/ai-task-pool-workflow` | `origin/governance/ai-task-pool-workflow` | `4242f99 chore(ai): add review task issue template` | `10 ahead / 156 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |
| `main` | `origin/main` | `f3f4178 docs(arch): baseline business/technical/runtime/deployment architecture` | `0 ahead / 38 behind` | `yes` | `none` | `keep` | repository default branch |
| `test/v1.1-core-baseline-clean` | `origin/test/v1.1-core-baseline-clean` | `8bd78e6 test(v1.1): 实现核心测试基线` | `1 ahead / 215 behind` | `yes` | `none` | `unknown` | has unique commits or diverged from origin/main; remote branch exists |

## 11. 本批建议

后续如果要做真正的本地安全删除，应先拆成单独批次，并至少满足：

1. 先处理 worktree 收口，减少“分支被占用”的 keep 项。
2. 再对 `unknown` 分支逐一检查最后 3 条 commit 与是否还有业务价值。
3. 仅当某分支相对 `origin/main` 不再保留唯一提交时，才进入 `safe-delete` 候选。
4. 本地删除与远程 branch-cleanup 必须分开治理。
