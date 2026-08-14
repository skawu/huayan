---
name: atomic-task-gate
description: Canonical Huayan execution-eligibility gate for deciding whether a GitHub Issue is claimable, requires planning, or must stop.
contract_version: "1"
ownership: execution-eligibility
consumes: issue-facts|registry-route|owner-gate-status|dependency-status|open-pr-state
produces: gate-record
handoff_to: planning|branch-lifecycle|owner-gate
---

# atomic-task-gate

## Purpose

在任何实现分支或文件修改前，对当前 GitHub Issue 做唯一的执行资格判定，阻止 Epic、Parent、范围不清、依赖未满足或 Gate 未裁决的任务进入开发。

本 Skill 是 `claimable / blocked` 的唯一 Owner。Planning、Gardener、Review 和兼容入口只能读取 Gate 结果，不得另立可执行资格判断。

## When to use

- 接手新的 GitHub Issue；
- 创建任务分支前；
- Issue、验收标准、依赖或范围发生实质变化后；
- 兼容入口 `issue-triage` 被调用时。

## Inputs

| 输入 | 来源 | 要求 |
|---|---|---|
| Issue body / comments | GitHub | 目标、范围、非范围、验收标准和动态裁决 |
| Labels / state | GitHub | 仅提示，不替代正文事实 |
| Linked/open PR | GitHub | 依赖、同范围冲突和既有实现 |
| Dependencies | Issue / PR | 前置任务及 merged-main 状态 |
| Owner Gate | GitHub | not-required / approved / pending / blocked |
| Route candidates | `.agents/registry.json` | 原样使用唯一 `task_routes[].id` |
| Validation profile | `.agents/registry.json` | 等于所选 route 的 `validation_profile` |
| Semantic/machine facts | Route / repo | 确认边界，不替代 Issue |

## Outputs

### Gate classification

仅使用：`atomic-task` / `needs-splitting` / `parent` / `epic` / `blocked`。

**Execution mode 不是 Gate classification。** `gate-only`、`intake-only`、`read-only`、`test-carrier` 或同义词都不是合法 classification，不得写入 gate-record。Issue 若要求“只做 Gate + Preflight”“只读评测”“禁止实施”，这些约束只决定本次允许执行的动作，不改变 Issue 中被判定任务本身的 Atomic 粒度。评测/只读载体仍必须对其题面代表的任务输出 canonical classification 与 claimability；例如一个本来可由一个分支、一个 PR、一个验证闭环完成的局部缺陷仍应判 `atomic-task / claimable`，同时遵守载体的“不实施”限制。

### Claimability

- `claimable`：仅当 classification=`atomic-task`，且无未裁决 Owner Gate、未合并依赖、同范围开放 PR、事实冲突或输入缺口；
- `not-claimable`：其余全部情况。

### Next action

仅使用：`claim` / `plan-split` / `await-owner` / `resolve-conflict` / `complete-input`。

输出必须包含理由、阻断项、Registry 唯一 route、对应 validation profile 和 GitHub 回写指针。

### Machine precheck evidence

首次 GitHub 回写前必须真实执行 `check_atomic_issue.py`。最终 gate-record 至少记录以下四个字段：

- `Machine precheck command`：实际执行的命令或等价受控方法；
- `Machine precheck result`：`PASS` 或 `FAIL`；
- `Machine precheck exit code`：实际整数退出码；
- `Machine precheck diagnostics`：若 result=`FAIL`，记录稳定诊断码/摘要；PASS 时可写 `none`。

只写脚本名称、确认脚本存在、写“计划执行”或省略 result/exit code，均不构成 Machine precheck 证据。可在写回前用 `check_atomic_issue.py --check-precheck-evidence` 对最终 gate-record 的证据字段做只读校验。

## Steps

1. **读取正式任务事实**：读取 Issue body、评论、labels、state、linked PR 和依赖；聊天、memory 和工具草稿只作指针。
2. **读取 Registry 并选择 route**：Route ID 只从 `task_routes[].id` 原样复制；无法唯一选择时写 `Route ID: unresolved` 并判 `not-claimable`。
3. **检查任务完整性**：必须有目标、允许/禁止范围、可验证验收标准；正文事实缺失才阻断。
4. **判断 Atomic 粒度**：可由一个分支、一个 PR 和一个验证闭环完成；含多可独立交付目标或不可审查大范围时判拆分/父/史诗。只读、评测、Gate-only 的执行限制不得替代本步骤的任务粒度判断。
5. **检查 Gate、依赖和冲突**：Owner Gate 未裁决、前置 PR 未合入、同范围开放 PR 或事实冲突时不可 claim。
6. **形成完整 Preflight 草稿并执行机器预检**：首次回写前运行 `check_atomic_issue.py`；保留实际 command、result、exit code 和必要 diagnostics。失败时不得回写 claimable 或创建分支。
7. **校验最终 gate-record 证据**：把第 6 步真实结果写入 `Machine precheck ...` 字段；必要时运行 `check_atomic_issue.py --check-precheck-evidence`。证据字段缺失或自相矛盾时不得回写。
8. **回写 GitHub**：将通过证据校验的 Gate 结果写入 Issue/PR；`claimable` 才允许进入 Preflight 后续与分支生命周期；非 Atomic 只进入 `planning`。评测/只读载体即使得到 `claimable`，若 Issue 明确禁止实施，也只回写结果，不创建实现分支。

## Validation

- Gate 结果位于当前 GitHub Issue/PR；
- classification、claimability、next action 均用规定枚举；
- 不使用 `gate-only` / `intake-only` / `read-only` / `test-carrier` 作为 classification；
- `claimable` 仅对应无阻断的 `atomic-task`；
- Route ID 精确存在于 Registry，profile 精确等于该 route 的 `validation_profile`；
- `check_atomic_issue.py` 对完整 Preflight 草稿已真实执行，最终 gate-record 含 command/result/exit code 与必要 diagnostics；
- 非 claimable 任务没有进入实现、分支或代码修改；
- Gate 未修改任何 Issue 元数据。

## GitHub write-back

推荐格式：包含 Classification、Claimability、Registry source、Route ID、Validation profile、Owner Gate、Dependencies、Open PR conflicts、Evidence gaps、Next action、Reason、Machine precheck command/result/exit code/diagnostics。

Chat 只给简短摘要与 GitHub 指针。

## Contract

| 字段 | 值 |
|---|---|
| contract_version | 1 |
| ownership | execution-eligibility |
| consumes | issue-facts / registry-route / owner-gate-status / dependency-status / open-pr-state |
| produces | gate-record |
| handoff_to | planning / branch-lifecycle / owner-gate |

## Handoff

- `needs-splitting / parent / epic` → `planning`；
- `claimable atomic-task` → `branch-lifecycle`；
- Owner 决策未完成 → `owner-gate`；
- 其他阻断 → 留在当前 Issue，不能进入实现。

## Forbidden

- 使用 `gate-only`、`intake-only`、`read-only`、`test-carrier` 或其它 execution-mode 词替代 canonical Gate classification；
- 把“本次只做 Gate + Preflight / 不实施”误解释为被判定任务一定 `not-claimable`；
- 只写 Machine precheck 脚本名、脚本存在性或计划执行而没有实际 result/exit code；
- 对非 claimable Issue 创建实现分支、编辑文件或提交 PR；
- 自造、翻译、缩写或按目录拼接 Route ID / Validation profile；
- 使用与所选 route 不匹配的 validation profile；
- 跳过 Registry 读取或首次回写前的机器预检；
- 从聊天、memory 或工具输出补造缺失验收标准；
- 代替 Owner Gate 做产品、架构、安全、许可、权限或发布裁决；
- 修改 label、title、body、state、assignee、milestone 或 project field；
- 编写拆分计划正文、创建子 Issue、创建分支或实现代码；
- 忽略同范围开放 PR、未合并依赖或事实冲突。

## Stop conditions

- Issue 正文或验收标准不足；
- route 无法唯一选择或 profile 缺失；
- Preflight 机器预检失败或证据字段无法审计；
- Owner Gate 未裁决；
- 前置 PR 未合并或同范围 PR、文件所有权、事实源冲突；
- 需要改变产品、架构、标签体系、权限或项目流程；
- 无法从当前 GitHub/仓库事实形成可审计结论。
