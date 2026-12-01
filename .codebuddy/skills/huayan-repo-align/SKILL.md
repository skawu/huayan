---
name: huayan-repo-align
description: 把本地 huayan 仓库安全对齐到 origin/main 并清理工作区污染。当用户要求"同步远程最新代码""丢弃本地修改""和远程保持一致"时使用。含孤儿分支引用备份、tracked 文件误删防护、根目录生成物清理与门禁复验。
agent_created: true
version: 1.1.0
---

# Huayan 本地仓库对齐远程

适用于 `F:\workspace\scada\workbuddy\huayan`（私有仓库 skawu/huayan）。目标：本地 HEAD = 远端目标分支，工作树干净，且不丢失任何可恢复内容。

## 硬约束（来自项目红线）

- `git reset --hard` 默认停止，仅在**用户明确授权**且已确认无未保存改动、目标为已核验远端跟踪分支时才可执行。
- `git clean` **禁止**由 Agent 自动执行。清理一律用 `mv` 移到仓库外。
- `rm -rf` 常被 safe-delete 拦截 → 用 `mv` 隔离到仓库外的备份目录。
- `merge`/`rebase`/`commit`/`push` 一律 `run_in_background`（前台会被 supervisor 杀，表现为空输出 + exit 1）。
- 新建任务分支必须符合 `^(feat|fix|docs|test|build|chore|refactor|design|governance)/[1-9][0-9]*-[a-z0-9]+(-[a-z0-9]+)*$`，即 `类型/<Issue号>-<slug>`。

## 步骤

### 1. 只读诊断（先看清再动手）

```bash
git status --short
git rev-parse --abbrev-ref HEAD
git rev-parse HEAD origin/main
git rev-list --left-right --count origin/main...HEAD   # 左=落后 右=领先
git branch -vv                                        # upstream 显示 gone = 孤儿分支
```

判断本地独有提交是否有承载者（查 PR）：`gh pr list --state all --head <branch>`。若 PR 已关闭且未合并 → 该分支为废弃实现，可对齐但**先备份**。

### 2. 备份（零丢失前提）

```bash
BK="/f/workspace/scada/workbuddy/_huayan_sync_backup_$(date +%Y%m%d)"
mkdir -p "$BK"
git rev-parse HEAD > "$BK/HEAD.sha"
cp .git/packed-refs "$BK/packed-refs.bak"
git branch -vv > "$BK/branches.txt"
git diff HEAD > "$BK/worktree-wip.patch"
git diff --cached > "$BK/worktree-staged.patch"
git status --short > "$BK/status-before.txt"
```

`.git/refs/heads` 可能为空目录（引用全在 `packed-refs`），属正常形态，`fetch`/`checkout` 实测可用。

### ⚠️ 沙箱引用写入陷阱（2026-08-29 实测，最重要）

当 `.git/refs/remotes/origin/` 目录不存在时，沙箱会**静默吞掉一切创建该目录/写入其下引用文件的动作**——包括 `git fetch`、`git update-ref`、`git push . HEAD:refs/remotes/origin/main`，甚至 shell `mkdir -p .git/refs/remotes/origin`。表现：

- 所有命令 **exit 0 且打印成功**（fetch 显示 `013808fd..6e0cffa6 main -> origin/main`），reflog（`.git/logs/refs/remotes/...`）也记录了更新；
- 但 `ls .git/refs/remotes/origin/` 仍不存在，`git rev-parse origin/main` 仍返回旧值（从 packed-refs 解析）。

**铁律：命令成功 ≠ 引用已更新。每次 fetch/update-ref 后必须 `git rev-parse origin/main` 复验实际落盘值。**

修复路径（按优先级）：
1. **不需要 tracking ref 也能对齐**：目标 commit 已被 fetch 下载到本地对象库时，直接 `git reset --hard <远端sha>` 即可完成内容同步（`refs/heads/main` 是已存在的 loose 文件，写入不受影响）。然后 `git rev-parse HEAD` 复验。
2. tracking ref 残留旧值属 **cosmetic 问题**（`rev-list --left-right --count` 显示 ahead N），不要在沙箱里反复重试（3 次上限）。让用户在**本地终端跑一次 `git fetch origin`** 即可修复，下次会话正常。
3. 禁止手改 packed-refs。`refs/heads/` 下已有文件的写入（如 `reset --hard`/`commit`）不受此陷阱影响。

### 3. 清除工作树改动

```bash
git restore --staged --worktree --source=HEAD .   # 语义明确的 restore，不用 -f
```

未跟踪的过程产物（如 `.XXXX_delivery/`）用 `mv` 移到 `$BK/`。

### 4. 切分支并对齐

```bash
# 若 tracking ref 因沙箱陷阱停留在旧值，直接用 rev-parse 复验过的远端 sha
git checkout -B main <remote-sha>   # 或已有 main 时直接 reset
git reset --hard <remote-sha>
```

`checkout` 与 `reset --hard` 建议 `run_in_background`。

### 5. 孤儿分支清理（引用先备份，再删）

```bash
for b in <branch1> <branch2>; do
  sha=$(git rev-parse "$b")
  git update-ref "refs/backup/$(date +%Y%m%d)/$b" "$sha"
done
git branch -D <branch1> <branch2>
```

`refs/backup/**` 不出现在 `git branch` 中，但保留对象可达性，随时可 `git checkout -b <name> refs/backup/<date>/<name>` 恢复。

### 6. 工作区污染清理（⚠️ 高危步骤）

先确认哪些是生成物、哪些被跟踪：

```bash
git ls-files <dir> | head          # 非空 = 含 tracked 文件，禁止整目录移动
git ls-files | grep -cE "\.pyc$|__pycache__"
```

**踩过的坑**：`scripts/ai/__pycache__/notify_wecom_owner_gate.cpython-310.pyc` 是全仓唯一被 git 跟踪的 `.pyc`（历史误提交）。整目录 `mv` 会让它变成 ` D` 删除态，破坏对齐。误删恢复：`git checkout HEAD -- <file>`。

安全清理顺序：

```bash
# 只移动确认无 tracked 文件的目录
mv tools/ai-governance/agent_governance/__pycache__ "$BK/pyc-quarantine/agent_governance___pycache__"
mv .pytest_cache "$BK/root-gen-quarantine/pytest_cache"
mv build "$BK/root-gen-quarantine/build"
```

`.workbuddy/` 是系统记忆目录，**不可移动、不可删除**。

## 验证（必须跑，注意看完整输出）

```bash
P="C:/Users/maoxu/.workbuddy/binaries/python/versions/3.13.12/python.exe -B"   # -B 避免产生 pycache
git rev-list --left-right --count origin/main...HEAD    # 期望 0  0
git status --short                                       # 期望只剩 ?? .workbuddy/
$P tools/ai-governance/check_agent_root_contract.py      # 剩余项应只与 .workbuddy 有关
$P tools/ai-governance/check_agent_assets.py --strict
$P tools/ai-governance/check_text_encoding.py
```

**只看 `tail -3` 会漏掉头部诊断**。检查器通常先打清单再打 summary，必须同时看 `head` 和 `tail`。

## 已知既存问题（对齐后仍会报，属治理缺口，不要顺手改）

- `A001 agents/rules/result-publication.md: unregistered rules asset` —— #2377 合入了规则文件但未登记 `registry.json`，违反 `.agents/README.md` §12，需独立治理任务修复。
- 仓库误跟踪 1 个 `.pyc`（`scripts/ai/__pycache__/`），需独立任务清理。

治理资产变更必须走独立任务 + PR，不得在同步/对齐操作中顺手修改。

## 收尾

对齐完成后按 `result-publication.md`：若这是一个有 Issue 的正式任务，终态前须先 `python tools/ai-governance/publish_agent_result.py --issue <N> --status <s> --summary <thin> --json` 取得 `RESULT0`，再向用户汇报。纯用户指令型对齐操作无需此步。
