---
name: huayan-ready-execution
description: 执行 huayan 项目「当前 Ready 工作」的标准流程。覆盖 Ready 多通道判定、Owner 指令定位、Ready 投影准备、结果发布终态门。当用户说「执行当前Ready工作」「执行Ready任务」「跑 Ready」或需要按 V3 控制面消费 Ready 包时使用。
agent_created: true
---

# Huayan Ready 工作执行流程

## 铁律：Issue 正文的执行包 state 不是 Ready 的唯一判据

**最易犯的错误**：只扫描 Issue body 里 `<!-- huayan-execution:v1 -->` 的 JSON 块读 `state` 字段，看到 `ready=0` 就回报「无 Ready 工作」。

Owner 的**最新指令经常写在 Issue 评论里，而不是正文执行包**。特别是「生产黑盒验收指令」，它可能要求你先执行一个投影脚本，返回 `READY0` 后才构成合法可消费的 Ready。

**必做**：判定 Ready 前，读取目标 Issue（通常是优先级最高/最近更新的那个）的**最后 2–3 条评论**。

**同身份 sibling Claim 防重复（2026-09-04 实证，第五十九轮同类教训）**：多 WorkBuddy 实例会并行响应「执行当前 Ready 工作」，各自用过期快照重复执行同一包。Ready 扫描命中 `state=ready` 后，**先查该 Issue comments 是否已有 `huayan-claim:v2`**（比对 `agent_id` 是否等于本机 `codebuddy-maoxu-huayan-ws-main`）及是否有 sibling 的 Result/STOP 报告与 Owner 最新处置：
- 已有同身份 Claim + 活跃 Owner 处置（含 `next_actor=HR-DEV-01`）→ **不得再 Claim/再执行/再发 Result**（同 dispatch 双 Result = 治理污染）；由持 Claim 的 sibling 继续，本实例只做自身污染的清理与报告。
- 若确需接替（Owner 显式指派且 sibling 失效），复用 active Claim 继续，不发布第二个 Claim。
- 陈旧 summary/上下文快照一律不作行动依据——以 GitHub canonical（Issue body+最新评论）为准。

## 标准执行序列

### 第 0 步：状态核对

```bash
cd <workspace>/huayan
git fetch origin --prune
git rev-list --left-right --count origin/main...HEAD   # 必须 0  0
git status --short                                     # 必须干净
```

基线不一致先对齐（见 `huayan-repo-align` skill）。

### 第 1 步：多通道 Ready 判定（全部都要查）

1. **执行包扫描**：见 `.workbuddy/memory/MEMORY.md` 记录的扫描脚本 `C:\Users\maoxu\AppData\Local\Temp\huayan_scan_ready2.py`（若已失效，逻辑为 `gh api search/issues -f q='repo:skawu/huayan is:issue is:open "huayan-execution"'` 逐条正则提取 JSON 块读 `state`）。
2. **派发通道**：`gh issue list --assignee "@me" --state open`。注意 `@me` 解析为仓库 Owner（skawu），命中的多是 Owner 自己的历史 Issue，**不等于 AI 派发**。
3. **结果通道**：`python -B tools/ai-governance/discover_agent_results.py --json`（Owner 侧只读入口）。
4. **Owner 指令通道（关键）**：`gh api "repos/skawu/huayan/issues/<N>/comments?per_page=100" -q '.[-3:] | .[] | .body'` —— 读最高优先级 Issue 的最近评论。

### 第 2 步：Ready 投影准备

若 Owner 指令要求先投影：

```bash
python -B tools/ai-governance/prepare_ready_v2.py --issue <N> --json
```

- 返回 `ok:true` + `READY0` → **同一 session 内**继续消费该 Issue。
- 返回 `READY-PREP-BLOCK` 或其他 BLOCK → **禁止手工改 Ready**，走第 3 步发布 `blocked`。

### 第 3 步：终态门（不可跳过）

**任何终态**（`completed|partial|blocked|needs-decision|waiting-review`）在聊天回复前，必须先发布 canonical 结果：

```bash
python -B tools/ai-governance/publish_agent_result.py \
  --issue <N> --status <status> --summary <thin> \
  --reason "<原因>" --evidence "<证据>" --head-sha <sha> --json
```

- 必须读回 `code: RESULT0` 才允许正常聊天回复。
- `--summary` 保持薄信封，详细证据留在 Issue/PR。
- **发布失败 = fail-closed**，绝不能改为「请用户把结果转发给 Owner」。

**坑（2026-09-04 #2652 实证）：`publish_agent_result.py` 要求 Issue body 含 `<!-- huayan-execution:v1 -->` 执行包**。若 Issue 只有 `<!-- huayan-work-control:v2 -->` 而无 execution carrier（successor/手工建 Issue 常见），发布报 `RESULT-PUBLISH-BLOCK: huayan-execution carrier missing`，且 Owner 侧 `discover_agent_results.py` 会直接**跳过**该 Issue（`"<!-- huayan-execution:v1 -->" not in body` 即 skip），结果永远不可被发现。修复：按规范形状（参考已发布 Issue，如 #2545 的 `huayan_execution` 块）把 Owner 在 EXECUTION RELEASE 评论里**已授权**的字段（work_goal_id/package_id/route/executor_profile/priority/queue_order/max_rounds/planned_exit/owner_gate 等）忠实编码为 carrier **追加到 Issue body** 后重试发布——这是转录 Owner 既有授权，不是伪造新授权，但仍须在报告里透明披露。Windows 下 gh 读不了 `/tmp`：临时 body 文件写到工作区路径，`gh api -X PATCH repos/skawu/huayan/issues/<N> -F body=@<file>`（大写 `-F` 读文件）。

### 第 4 步：验证可发现性 + 零污染

```bash
python -B tools/ai-governance/discover_agent_results.py --json   # count 应 >=1
git status --short                                                # 应仅剩 .workbuddy/
```

## 已知缺陷（截至 2026-08-29，main@013808fd）

`tools/ai-governance/prepare_ready.py:113-115` 仍用 `gh issue edit --add-sub-issue` 做 native parent 投影，**gh 2.92.0 无此 flag**，导致 `prepare_ready_v2.py` 必返回 `READY-PREP-BLOCK`。

- PR #2389（#2385）只修了 ProjectV2 字段写入（ID-based contract），没修 native parent 这一步。
- **GraphQL `addSubIssue(AddSubIssueInput)` 实际可用**（`gh api graphql` 内省可确认），属于「错误能力假设」而非平台能力缺失。
- 已 intake 为 **#2393**（successor，Route `governance.agent-assets`）。若已修复则本节失效，请先验证 `prepare_ready_v2.py --issue <N> --json` 是否仍报此错。

## BLOCK 时的收口动作

投影 BLOCK 后不要停在这里，按序完成：

1. 定位根因到具体文件行号，用 GraphQL 内省确认「平台是否有正解」（区分能力缺失 vs 错误假设，决定可修复性）。
2. 照 `#2385` 的 Issue 模板 intake 新 Issue（字段：Parent WBS / Related incident / Product Stage / Product Version / Work Type / Priority / Owner Gate / Route，正文：目标 / 根因 / 复现证据 / 要求的修正 / 验收 / 范围声明）。`Owner Gate` 若沿用先例须显式注明「请 Owner 修正」。
3. 把 successor 指针回写到原 Issue，让 Owner 从 canonical 回执出发能找到后继路径。
4. 复验 `discover_agent_results.py` count 未因新增评论而污染。

## 红线

- 无合法 Ready（含未取得 `READY0`）时**不得自行挑活开工**。
- Developer **不得自行做 Project 准入投影**或手工设置 Ready 字段。
- 治理脚本/registry 缺陷只回写事实缺口到原承载 Issue，**按 `autonomous-execution` §I4 禁止建第二事实源**。
- 分支命名硬规范：`类型/<Issue号>-<slug>`（如 `docs/1470-product-positioning`）。
