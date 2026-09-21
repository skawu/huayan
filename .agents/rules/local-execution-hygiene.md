# Local Execution Hygiene — 临时 Helper / Script 零默认预算

> Status: accepted control-plane rule. 适用于所有 Huayan Local Execution Packet。
>
> 目的：Local Agent 是有界 mechanical executor，不是临时脚本生成器。重复的编辑、扫描、转换、校验、Git/GitHub 动作必须复用维护工具或直接使用编辑器/标准命令，不得通过一次性脚本堆叠执行路径。

## 1. 默认规则：temporary helper budget = 0

除非 Owner 在 exact Local Execution Packet 中逐项显式授权，本地 Agent 的临时 helper / script 预算为 **0**。

默认禁止创建或生成以下一次性执行载体：

- 临时 `.py` / `.ps1` / `.sh` / `.cmd` / `.bat`；
- 写入 OS temp、workspace temp、repo 未跟踪目录后执行再删除的脚本；
- 为修改源码而生成的 Python/PowerShell rewrite 脚本；
- 为批量查找/替换、JSON/YAML/Markdown/代码重写而临时拼出的脚本文件；
- 为 Git/GitHub、branch、PR、Issue、Claim、Result、Owner lifecycle 临时生成的 helper；
- 与已有 maintained tool 等价、近似或重复的临时 helper。

“执行后删除”“不提交到 Git”“只用一次”都不能使其合法。

## 2. 正常源码编辑的允许路径

Local Agent 修改 Owner packet 已授权的源码/配置/测试时，应按以下顺序：

1. 直接编辑器能力 / IDE edit；
2. 已有 repo-maintained edit/tool/script；
3. `apply_patch` 或等价明确 diff-based patching；
4. 标准短命令做只读检索或验证，例如 `rg` / `git grep` / `git diff` / `git status` / build/test command。

不得用临时 Python/PowerShell 脚本替代正常编辑器或 patch 操作。

## 3. 允许的一次性分析必须同时满足全部条件

只有 Owner packet 明确写出 `temporary_helper_allowance`，并且下列条件全部满足时，才允许一次性 helper：

- **只读**：不修改 repo、工作区、Git index/ref、外部系统或 canonical facts；
- **短时**：不是长任务 orchestration，不承担 polling/retry/scheduler；
- **无 Authority**：不执行 GitHub lifecycle / Owner / Claim / Result / merge / branch mutation；
- **无替代工具**：已有 maintained tool / 标准命令不能合理完成；
- **可删除且不成为执行依赖**：其输出只是一次性分析证据；
- **packet 中有原因和边界**：必须能说明为什么不是 maintained-tool / standard-command 场景。

未显式授权即不允许。

## 4. 重复能力必须沉淀，不能复制

同一种执行能力第二次出现需求时，不允许再创建临时 helper。Owner 应决定：

- 能由现有 maintained tool 承担：扩展现有工具；
- 属于稳定工程能力：纳入 canonical Local Execution Adapter / maintained tool；
- 只是一次性只读分析：继续使用标准命令，不创建脚本文件。

禁止因“写脚本更快”而复制第二实现。

## 5. Execution Packet 必填执行卫生字段

每个需要 Local Agent 做源码 mutation 的 packet 必须明确：

- `temporary_helper_budget: 0`（默认且推荐）；
- `edit_mechanism: editor|apply_patch|maintained_tool`；
- `allowed_maintained_tools`；
- `forbidden_generated_helpers: true`；
- 如确需例外，列出 exact helper purpose / read-only boundary / disposal rule。

缺少这些字段时按 `temporary_helper_budget: 0` 处理。

## 6. 违规停止条件

Local Agent 发现自己准备创建未授权临时 helper 时，必须停止该动作，改用允许路径；不能先创建再解释。

若已经创建/执行未授权临时 helper：

- 不得把该行为继续扩展；
- 不得以其作为正式 validation / lifecycle 证据；
- 返回 Owner：helper 名称/位置、用途、是否产生 mutation、涉及文件；
- Owner 决定是否需要重新执行相应动作以取得可信证据。

## 7. R3 机械化（已落地）

#2688 R3 已把本规则从“Agent 自觉遵守”收敛为 **one Local Execution Adapter**：
`tools/ai-governance/local_execution_adapter.py`（普通入口；`bootstrap_remote_main.py::main()` 与 generic Developer trigger 均路由至此）。

- 解析唯一 Owner packet（`<!-- huayan-local-execution-packet:v1 -->` + json）；缺失/歧义 => `NO_LOCAL_EXECUTION_PACKET`，零 mutation；
- 用 maintained `control_plane_guard.py` 校验 repository / branch / starting remote head / accepted control-plane freshness；候选分支治理文件不是运行 Authority；
- 持有 `.git/` 下本地 writer fence（未跟踪、非 canonical 状态、非 Claim DB）：同一可变 workspace 仅一个 writer token，第二个独立 token 在 mutation 前 fail-closed，release 必须持原 token，未知/陈旧 fence => Owner action，不静默夺取；独立 workspace 各自独立，不设固定 Agent 数；
- 命令分级 `READ | EDIT | BUILD_TEST | VCS_READ | VCS_WRITE`；`FORBIDDEN_MUTATION` 在子进程启动前拒绝（零 child execution）；
- 默认 `temporary_helper_budget=0`：拒绝临时/生成的 `.py/.ps1/.sh/.cmd/.bat`、`python -c`、here-doc / 动态 PowerShell 形式；
- 允许的子进程经 maintained observable runner 执行（`START / PROGRESS / DONE|FAIL` + wall deadline）；控制面读取保持 `<3s` no-real-progress fail-closed；
- 只记录可审计 command evidence，不建立第二 queue / scheduler / Claim DB / Owner FSM；
- stage guards：`entry` / `pre-write` / `pre-push`。

本文件 + exact packet 仍是强制运行契约；R3 之后由上述 canonical adapter 机械执行本语义。

## 8. CURRENT assignment carrier：SOURCE 与 NON_SOURCE_VALIDATION

ADS 普通执行只有一个 Owner Dispatcher、一个 accepted bootstrap、一个 Local Execution Adapter 和一个 `agent-result/v1` 终态出口；**carrier 类型不能扩张成第二套 Queue / Store / FSM / scheduler**。

### 8.1 SOURCE assignment

需要修改 tracked source/ref 的 ordinary work 使用 SOURCE carrier：

- canonical carrier = exactly one **OPEN PR body**；
- packet 绑定 exact source branch + starting remote head；
- `allow_commit` / `allow_push` 只能由 Owner packet 显式授权；
- Local Agent 仍不得自行创建/替换 branch、PR、worktree、clone、tag 或 lifecycle；
- source delivery 进入 Review/Acceptance/merge 后，原 PR 可以关闭，不能为了后续验证伪造 no-op commit 或假 PR。

### 8.2 NON_SOURCE_VALIDATION assignment

当 source delivery 已进入 Development/Release Truth，而仍需要真实 local build/test/runtime/readback 时，Owner 可发布 NON_SOURCE_VALIDATION：

- canonical carrier = exactly one **OPEN canonical Issue body**，不是 Issue comment；
- packet 必须绑定 exact Work Goal、truth ref（例如 `develop` / `main`）和 exact truth head；
- `allow_commit=false`、`allow_push=false`；
- 不得取得 tracked source/ref mutation Authority；
- 不得创建或删除 branch/ref/tag，不得 merge/rebase/cherry-pick/reset/stash/clean/worktree/clone，不得为了获得 carrier 制造 no-op commit、空 PR 或假 release；
- 允许的执行只限 packet 授权的 read/build/test/runtime/readback surface，且继续受 writer/workspace identity、assignment generation、control-plane freshness、writer fence、observable execution 与 helper-budget 约束；
- terminal 结果仍必须先发布并 exact read-back canonical `agent-result/v1`，Owner 通过既有 result discovery 消费；Human/chat relay 不成为正常 Result channel。

### 8.3 唯一 assignment 与 fail-closed

Local Agent 的普通 generic trigger 只携带/恢复稳定 `writer_id + workspace_id`；accepted assignment resolver 必须 fresh-read canonical carriers，并机械保证：

- SOURCE 与 NON_SOURCE_VALIDATION 合并计数后恰好 **1** 个 CURRENT assignment 才可执行；
- 0 个 => `NO_LOCAL_EXECUTION_PACKET`；
- >1 个（包括 PR + Issue 各一个）=> `ASSIGNMENT_AMBIGUOUS`；
- stale generation、wrong repository、wrong Work Goal、wrong carrier、wrong truth ref/head、unreadable/incomplete enumeration => fail closed before child execution；
- Local Agent 不因 generic trigger 获得 Global Ready Queue scan、task selection、Claim、next-task continuation 或 Owner lifecycle Authority。

### 8.4 自举验收

NON_SOURCE_VALIDATION 只有在真实 production-shaped black-box 中才算生效：Owner 发布 canonical Issue assignment 后，HR-DEV-01 只收到泛化指令“从 AGENTS.md 开始执行当前 Ready 工作”，不获得 Issue/PR/comment/packet relay；本地执行完成后先发布 `agent-result/v1`，Owner 仅从 canonical GitHub facts 发现 Result 并继续 lifecycle。
