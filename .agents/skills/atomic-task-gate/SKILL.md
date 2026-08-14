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

在任何实现分支或文件修改前，对当前 GitHub Issue 做唯一执行资格判定。Planning、Review 等只能读取 Gate 结果，不得另立 `claimable / blocked` 判断。

## When to use

- 接手新 Issue、创建任务分支前；
- Issue、验收、依赖或范围实质变化后；
- 兼容入口 `issue-triage` 被调用时。

## Inputs

| 输入 | 来源 | 要求 |
|---|---|---|
| Issue body / comments | GitHub | 目标、范围、验收与动态裁决 |
| Labels / state | GitHub | 仅提示，不替代正文 |
| Linked/open PR | GitHub | 依赖、同范围冲突、既有实现 |
| Dependencies | Issue / PR | 前置任务 merged-main 状态 |
| Owner Gate | GitHub | not-required / approved / pending / blocked |
| Route / profile | `.agents/registry.json` | 原样使用 route 及其 `validation_profile` |
| Semantic/machine facts | Route / repo | 确认边界，不替代 Issue |

## Outputs

### Gate classification

仅使用：`atomic-task` / `needs-splitting` / `parent` / `epic` / `blocked`。

Execution mode 不得充当 classification：`gate-only`、`intake-only`、`read-only`、`test-carrier` 及同义词均非法。“只做 Gate + Preflight / 只读评测 / 禁止实施”只限制本次动作，不改变题面任务粒度；代表任务可由一个分支、一个 PR、一个验证闭环完成时仍判 `atomic-task`。

### Claimability

- `claimable`：仅 classification=`atomic-task` 且无 Owner Gate、依赖、同范围 PR、事实冲突或输入缺口；
- `not-claimable`：其余情况。

### Next action

仅使用：`claim` / `plan-split` / `await-owner` / `resolve-conflict` / `complete-input`。

最终 gate-record 必须含理由、阻断项、唯一 Route/profile 和 Machine precheck 证据：`command/method`、`result=PASS|FAIL`、整数 `exit code`；FAIL 另含稳定 diagnostic code/摘要。仅写脚本名、脚本存在或“计划执行”不算证据。

## Steps

1. **读取任务事实**：Issue body、评论、labels、state、linked PR、依赖；聊天/memory 仅作指针。
2. **选择 route**：只用 Registry `task_routes[].id`；无法唯一选择时 `Route ID: unresolved`、profile=`unresolved`、`not-claimable`。
3. **检查完整性**：目标、允许/禁止范围、可验证验收必须足够。
4. **判断 Atomic 粒度**：按题面任务本身判断，不用评测/只读 execution mode 代替粒度判断。
5. **检查 Gate/依赖/冲突**：Owner pending、依赖未合并、同范围 PR 或事实冲突时不可 claim。
6. **执行机器预检**：首次回写前对完整 Preflight 草稿运行 `check_atomic_issue.py`，保留实际 command/result/exit code/diagnostics；失败不得 claim。
7. **校验证据**：可用 `check_atomic_issue.py --check-precheck-evidence` 检查最终 gate-record 的 precheck 四字段。
8. **回写 GitHub**：只有 `claimable` 才可进入后续分支生命周期；若 Issue 明确只读/不实施，即使题面任务 claimable，也只回写 Gate，不创建实现分支。

## Validation

- classification、claimability、next action 使用规定枚举；
- execution-mode 词未作为 classification；
- Route/profile 与 Registry 一致，unresolved 成对出现；
- Machine precheck 已真实执行并有 command/result/exit code；FAIL 有 diagnostics；
- 非 claimable 未进入实现；只读载体未因 claimable 越过“不实施”限制；
- Gate 未修改 Issue 元数据。

## GitHub write-back

包含 Classification、Claimability、Registry source、Route ID、Validation profile、Owner Gate、Dependencies、Open PR conflicts、Evidence gaps、Next action、Reason、Machine precheck command/result/exit code/diagnostics。Chat 只给摘要与 GitHub 指针。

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
- Owner 未裁决 → `owner-gate`；
- 其他阻断 → 留在当前 Issue。

## Forbidden

- 自造 classification、Route ID 或 Validation profile，或使用 route/profile 不匹配；
- 把评测/只读 execution mode 当任务 classification/claimability；
- 只写 precheck 脚本名/存在性/计划而无真实 result/exit code；
- 跳过 Registry 或首次回写前机器预检；
- 非 claimable 创建实现分支、编辑文件或提交 PR；
- 从聊天/memory 补造验收；代替 Owner 做产品/架构/安全/许可/权限/发布裁决；
- 修改 Issue label/title/body/state/assignee/milestone/project field；
- 编写拆分计划正文、创建子 Issue、分支或实现代码；
- 忽略同范围 PR、未合并依赖或事实冲突。

## Stop conditions

- Issue/验收不足，route/profile 无法合法解析；
- Machine precheck 失败/证据不可审计，或 Owner Gate 未裁决；
- 前置 PR 未合并、同范围 PR/所有权/事实源冲突；
- 需要改变产品、架构、标签、权限或流程；
- 无法从 GitHub/仓库事实形成可审计结论。
