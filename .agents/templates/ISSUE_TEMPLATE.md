## 背景

## 目标

## 范围

## 不做范围

## 验收标准

## Atomic Task 静态执行合同

> 仅 Atomic Task 填写。以下字段属于静态 Issue contract，不是运行时状态；每项在 Issue body 中最多出现一次。`defined/backlog` 阶段**不得**预写 `huayan-work-control:v2`。Owner 仅在 Structural Admission PASS 后首次发布 Work Control v2。

Work Goal ID: <稳定 Work Goal ID>
Package ID: <稳定 Package ID>
Parent WBS: #<直接父 WBS Issue>
Project: Project #2
Work Type: AtomicTask
Product Stage: <精确 Project Product Stage option>
Product Version: <精确 Product Version option>
Priority: <P0|P1|P2|P3>
Queue Order: <正整数>
Executor Profile: <精确 executor profile>
Route: <精确 registry task_routes[].id>
Dependency Issues: []
Dependency PRs: []
Base Policy: remote-main-at-claim
Owner Gate: <approved|not-required>
Max Rounds: <1..5>
Planned Exit: completed
Primary Responsible Role: <HR-01|HR-02|HR-03|HR-04|HR-05|HR-DEV-01>
Acceptance Role: <HR-05|其他 #2434 验收角色>
Handoff To: <下游角色或 Issue 号，无则 none>
Execution Role: <HR-DEV-01|其他唯一执行角色>

### Developer Closure（仅 Developer 执行任务填写）

Developer Closure: Result v2 / waiting-review

> `Primary Responsible Role` / `Acceptance Role` / `Handoff To` / `Execution Role` 是 #2434 静态归属字段，供角色队列派生只读视图做 fail-closed 过滤；缺失或歧义即 BLOCK，绝不以角色队列视图替代或分区全局 Developer Ready 队列。
>
> `Developer Closure` 是**静态 authoring/admission 事实**，不是运行时状态，也**不是** Work Control v2 字段（19 字段面不变）。仅当本任务由 `Execution Role: HR-DEV-01` 执行时必填，且必须逐字为 `Result v2 / waiting-review`；缺失、非原子任务或实现中仍需 Owner 裁决的范围一律 Ready BLOCK / replan / split，不得由 Developer 在实现中自行发现范围。非 Developer 执行的任务本段留空。

> `Dependency Issues` / `Dependency PRs` 非空时使用逗号分隔正整数，例如 `Dependency Issues: 123, 456`。不得在评论或 Preflight 中再次复制同名静态字段形成第二套可解析合同；变更静态合同属于 Owner 事实变更，进入 Ready 后不得由 Developer 改写。
