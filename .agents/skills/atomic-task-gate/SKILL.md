---
name: atomic-task-gate
description: Canonical Huayan execution-eligibility gate for deciding whether a GitHub Issue is claimable, requires planning, or must stop.
---

# atomic-task-gate

## Purpose

在任何实现分支或文件修改前，对当前 GitHub Issue 做唯一的执行资格判定，阻止 Epic、Parent、范围不清、依赖未满足或 Gate 未裁决的任务进入开发。

本 Skill 是 `claimable / blocked` 的唯一 Owner。Planning、Gardener、Review 和兼容入口只能读取 Gate 结果，不得另立可执行资格判断。

## When to use

- 接手新的 GitHub Issue；
- 创建任务分支前；
- Issue、验收标准、依赖或范围发生实质变化后；
- PR 审查发现实际变更可能越过原 Gate；
- 兼容入口 `issue-triage` 被调用时。

## Inputs

| 输入 | 来源 | 要求 |
|---|---|---|
| Issue body / comments | GitHub | 目标、范围、非范围、验收标准和动态裁决 |
| Labels / state | GitHub | 仅作为提示，不能替代正文事实 |
| Linked/open PR | GitHub | 依赖、同范围冲突和既有实现 |
| Dependencies | Issue / PR | 前置任务及 merged-main 状态 |
| Owner Gate | GitHub | not-required / approved / pending / blocked |
| Route candidates | `.agents/registry.json` | 必须原样使用唯一 `task_routes[].id`，不得自造描述性 ID |
| Validation profile | `.agents/registry.json` | 必须等于所选 route 的 `validation_profile` |
| Semantic/machine facts | Route / repo | 用于确认边界，不用于替代 Issue |

## Outputs

### Gate classification

只能使用以下枚举：

- `atomic-task`
- `needs-splitting`
- `parent`
- `epic`
- `blocked`

### Claimability

- `claimable`：仅当 classification=`atomic-task`，且没有未裁决 Owner Gate、未合并依赖、同范围开放 PR、事实冲突或输入缺口；
- `not-claimable`：其余全部情况。

### Next action

只能使用：

- `claim`
- `plan-split`
- `await-owner`
- `resolve-conflict`
- `complete-input`

输出必须包含理由、阻断项、Registry 中的唯一 route、该 route 对应的 validation profile 和 GitHub 回写指针。

## Steps

1. **读取正式任务事实**
   - 读取 Issue body、全部相关评论、labels、state、linked PR 和依赖；
   - 聊天、memory 和工具草稿只作指针，不能补造验收标准或裁决。

2. **读取 Registry 并选择 route**
   - 必须读取 `.agents/registry.json`；
   - Route ID 只能从 `task_routes[].id` 原样复制；
   - Validation profile 只能从所选 route 的 `validation_profile` 原样复制；
   - 不得使用自造缩写、自然语言别名、旧 Route 名或根据目录拼接 ID；
   - 无法唯一选择时写 `Route ID: unresolved` 与 `Validation profile: unresolved`，并判为 `not-claimable`。

3. **检查任务完整性**
   - 必须有一个明确目标、允许范围、禁止范围和可验证验收标准；
   - 标签缺失本身不阻断，正文事实缺失才阻断；
   - route 必须能够唯一选择，validation profile 必须存在。

4. **判断 Atomic 粒度**
   - 一个 Atomic Task 可涉及一个主要职责边界下的一组直接相关文件；
   - 不机械要求“一个文件”或“一个模块”；
   - 必须能由一个分支、一个 PR 和一个验证闭环完成；
   - 若包含多个可独立交付目标、多个事实 Owner、互不依赖的验证闭环或不可审查的大范围，判 `needs-splitting` / `parent` / `epic`。

5. **检查 Gate、依赖和冲突**
   - Owner Gate 为 pending/required/blocked 时不可 claim；
   - 前置 PR 未合入 main 时不可 claim；
   - 同范围开放 PR、文件所有权冲突或互斥事实存在时判 blocked；
   - Gate 只识别 Owner Gate 触发与状态，不替代 Owner 裁决。

6. **形成完整 Preflight 草稿并执行机器预检**
   - 选择一个 classification；
   - 判断 claimability；
   - 选择一个 next action；
   - 列出 route、profile、缺口、依赖和停止条件；
   - 将完整 Issue/Preflight 草稿保存为 UTF-8 临时文件；
   - 在首次 GitHub 回写前运行：

```bash
python tools/ai-governance/check_atomic_issue.py --file <preflight-file> --open-pr-check <clear|none|no-overlap>
```

   - checker 失败时不得回写 claimable、创建实现分支或进入开发；先修正 Route/Profile/Gate 输入。

7. **回写 GitHub**
   - 将通过机器预检的 Gate 结果写入当前 Issue/PR 评论；
   - `claimable` 时才允许进入 Preflight 和分支生命周期；
   - 非 Atomic 时只进入 `planning`，不创建实现分支。

## Validation

- Gate 结果位于当前 GitHub Issue/PR；
- classification、claimability 和 next action 均使用规定枚举；
- `claimable` 仅对应无阻断的 `atomic-task`；
- Route ID 精确存在于 Registry，validation profile 精确等于该 route 的 `validation_profile`；
- `unresolved` 只用于 `not-claimable` 的拆分或阻断任务；
- `check_atomic_issue.py` 对完整 Preflight 草稿返回 PASS；
- 验收标准、依赖、Owner Gate 和开放 PR 已核对；
- 非 claimable 任务没有进入实现、分支或代码修改；
- Gate 未修改任何 Issue 元数据。

## GitHub write-back

推荐格式：

```markdown
## Atomic Task Gate

- Classification: atomic-task / needs-splitting / parent / epic / blocked
- Claimability: claimable / not-claimable
- Registry source: .agents/registry.json@<commit-or-branch>
- Route ID: <exact task_routes[].id or unresolved>
- Validation profile: <exact route validation_profile or unresolved>
- Owner Gate: <status + link>
- Dependencies: <merged-main / pending list>
- Open PR conflicts: none / <list>
- Evidence gaps: none / <list>
- Next action: claim / plan-split / await-owner / resolve-conflict / complete-input
- Reason: <concise evidence-based explanation>
- Machine precheck: PASS / <stable error codes>
```

Chat 只给简短摘要与 GitHub 指针。

## Forbidden

- 对非 claimable Issue 创建实现分支、编辑文件或提交 PR；
- 自造、翻译、缩写或按目录拼接 Route ID / Validation profile；
- 使用与所选 route 不匹配的 validation profile；
- claimable 任务使用 `unresolved` Route/Profile；
- 跳过 Registry 读取或首次回写前的机器预检；
- 把标签、文件数量或单模块规则机械等同于 Atomic；
- 从聊天、memory 或工具输出补造缺失验收标准；
- 代替 Owner Gate 做产品、架构、安全、许可、权限或发布裁决；
- 修改 label、title、body、state、assignee、milestone 或 project field；
- 编写拆分计划正文、创建子 Issue、创建分支或实现代码；
- 忽略同范围开放 PR、未合并依赖或事实冲突。

## Stop conditions

- Issue 正文或验收标准不足；
- route 无法唯一选择或 profile 缺失；
- Route ID 不存在于 Registry，或 Profile 与 Route 不匹配；
- Preflight 机器预检失败；
- Owner Gate 未裁决；
- 前置 PR 未合并；
- 同范围 PR、文件所有权或事实源冲突；
- 需要改变产品、架构、标签体系、权限或项目流程；
- 无法从当前 GitHub/仓库事实形成可审计结论。
