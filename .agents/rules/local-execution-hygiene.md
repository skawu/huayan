# Local Execution Hygiene — 临时 Helper / Script 零生成

> Status: accepted control-plane rule. 适用于所有 Huayan Local Execution Packet。
>
> 目的：Local Agent 是有界 mechanical executor，不是临时脚本生成器。重复的编辑、扫描、转换、校验、Git/GitHub 动作必须复用维护工具或直接使用编辑器/标准命令，不得通过一次性脚本堆叠执行路径。

## 1. 硬规则：temporary helper / script 一律禁止

V4.0 中本地 Agent 不得创建、生成、执行或删除临时 helper / script；不存在 Owner 授权例外。所有执行能力必须来自维护在仓库中的工具、编辑器/patch 或标准命令。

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

## 3. 一次性分析也不得生成 helper

一次性只读分析只能使用标准命令或已维护工具；不得为了分析再生成脚本文件。

标准命令或已有 maintained tool 无法满足需求时，必须先把能力纳入仓库维护工具并走 Owner Review；本地 Agent 不得以临时文件绕过统一规划。

## 4. 重复能力必须沉淀，不能复制

同一种执行能力第二次出现需求时，不允许再创建临时 helper。Owner 应决定：

- 能由现有 maintained tool 承担：扩展现有工具；
- 属于稳定工程能力：纳入 canonical Local Execution Adapter / maintained tool；
- 只是一次性只读分析：继续使用标准命令，不创建脚本文件。

禁止因“写脚本更快”而复制第二实现。

## 5. Execution Packet 必填执行卫生字段

每个需要 Local Agent 做源码 mutation 的 packet 必须明确：

- `temporary_helper_budget: 0`（硬约束，不存在例外）；
- `edit_mechanism: editor|apply_patch|maintained_tool`；
- `allowed_maintained_tools`；
- `forbidden_generated_helpers: true`；
- 缺少这些字段时按 `temporary_helper_budget: 0` 处理；任何非零值都使 packet 无效。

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
- 硬拒绝 `temporary_helper_budget!=0` 以及临时/生成的 `.py/.ps1/.sh/.cmd/.bat`、`python -c`、here-doc / 动态 PowerShell 形式；
- 允许的子进程经 maintained observable runner 执行（`START / PROGRESS / DONE|FAIL` + wall deadline）；控制面读取保持 `<3s` no-real-progress fail-closed；
- 只记录可审计 command evidence，不建立第二 queue / scheduler / Claim DB / Owner FSM；
- stage guards：`entry` / `pre-write` / `pre-push`。

本文件 + exact packet 仍是强制运行契约；R3 之后由上述 canonical adapter 机械执行本语义。
