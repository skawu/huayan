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

## 7. R3 机械化目标

#2688 R3 必须把本规则从“Agent 自觉遵守”收敛为 **one Local Execution Adapter** 的可执行策略：

- 所有 Local Agent shell/process action 通过一个 canonical execution adapter；
- adapter 对命令做 `READ | EDIT | BUILD_TEST | VCS_READ | FORBIDDEN_MUTATION` 分类；
- 默认阻止生成/执行未授权临时 `.py/.ps1/.sh/.cmd/.bat` helper；
- source mutation 只允许 packet 声明的 edit mechanism / maintained tool；
- adapter 记录可审计 command evidence，但不建立第二 queue / scheduler / Claim DB / Owner FSM；
- 仍遵守 `<3s` no-real-progress fail-closed 与 legitimate long build/test observable runner。

R3 完成前，本文件 + exact packet 是强制运行契约；R3 完成后由 canonical adapter 机械执行本语义。
