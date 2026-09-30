# Owner Direct Execution First / Delegation Necessity

> 状态：规范
> Role Semantic Authority：#2944
> Machine Role Source：`.agents/roles/catalog.json` + `.agents/roles/project-role-manifest.json`
> Machine API：`tools/ai-governance/agent_governance/roles.py`
> Machine Gate：`tools/ai-governance/check_owner_delegation_gate.py`

## 1. 唯一角色模型

ADS 一级角色族只有：

`Human | Owner | Executor`

Huayan 当前启用的 Owner Profiles：

- `OWNER.PRODUCT`
- `OWNER.ARCHITECTURE`
- `OWNER.DELIVERY`
- `OWNER.ENGINEERING`
- `OWNER.QUALITY`
- `OWNER.EXPERIENCE`

Huayan 当前启用的 Executor Profile：

- `EXECUTOR.DEVELOPER`

Profile 列表、authority domains、capability domains、legacy alias 只能由 Role Catalog / Project Role Manifest 定义；本 Rule 不复制第二份映射表。历史角色编码只允许作为兼容输入经 Role API 立即归一化，active Rule、Work Control、Assignment、Result、Status 和新的 Issue/PR Authority 不得反向输出 legacy 编码。

`Worker` 是 Executor runtime instance，不是角色；`Agent` 是运行载体/宿主概念，不是角色；`Developer` 是 `EXECUTOR.DEVELOPER` 的展示语义，不是第四种一级角色。

## 2. 核心原则：Owner Direct Execution First

负责人不是“派单员”。每个 Owner Profile 对其 Authority 范围承担两类责任：

1. **语义/决策责任**：产品、架构、交付、工程治理、质量、体验等对应 Authority 必须由 Owner 自己完成，不得委托给 Executor；
2. **直接执行责任**：Owner 当前工具可以安全完成的分析、设计、规划、GitHub 操作、Review、Acceptance、merge/closure、Issue/PR 维护等动作，Owner 必须直接执行，不能仅因为 Executor 也具备工具能力就转交。

固定推导：

`work -> authority ownership -> required capability -> Owner current capability -> delegation necessity`

若 Owner 已具备 required capability：

`delegation_required = false`

Owner 必须直接执行。

不得因“更方便”“实现相关”“Executor 也有权限”“本地更适合”“模型更强”“减少 Owner 工具调用”等便利性理由委托。

## 3. Role-first / runtime-model neutral

Authority 唯一合法推导：

`Human role assignment -> ADS Role/Profile -> semantic Authority`

禁止：

`local/remote -> role`

`workspace/path -> role`

`client/provider/model -> role`

`GitHub/shell/build capability -> Owner Authority`

因此：

- Owner 无论运行在本地、远端或其它宿主，都保持其 Profile 的 Authority；
- `EXECUTOR.DEVELOPER` 无论运行在哪里，都不会因 shell、GitHub、workspace 写权限或更强模型获得 Owner Authority；
- 同一 Agent 实例可由 Human 重新分配角色；角色变化只改变 Authority/Profile，不自动创建新 workspace、clone、queue、FSM、Store 或第二套 ADS；
- 同一 physical workspace 可在不同时间服务不同角色，但同一时刻仍受 single-writer / fence / branch / clean-baseline 规则约束；
- 模型、厂商、客户端、运行位置、workspace 只可作为 capability/runtime/diagnostic metadata，不能参与 Ready/Blocked、Owner Gate、Delegation、Review、Acceptance 或 Authority 判断。

## 4. 永不可委托的 Owner Authority

### `OWNER.PRODUCT`
不得委托：产品定位、Product Version / FR / Feature、产品边界、产品详细设计、产品语义验收。

### `OWNER.ARCHITECTURE`
不得委托：架构设计、ADR、Authority/Schema/服务边界、Implementation Readiness、架构 Review。

### `OWNER.DELIVERY`
不得委托：WBS/DAG/依赖/优先级、Project 状态、Ready admission、调度策略、收口计划。

### `OWNER.ENGINEERING`
不得委托：ADS、构建/Git/Validation/Agent 工程规则、工程 Review、工程治理决策。

### `OWNER.QUALITY`
不得委托：Acceptance 设计、质量 Review、Go/No-Go、发布判定。

### `OWNER.EXPERIENCE`
不得委托：IA / UX / UI、Designer-Runtime 交互、原型、Design System、icon/symbol/visual asset、Experience Review / Acceptance。

体验 Owner 不因此获得 `OWNER.QUALITY` 的 release Acceptance Authority；不同 authority domain 必须保持边界。

任一 Owner 的 Review / Decision / Disposition / Acceptance / merge authorization 等 Authority 动作均不可委托给 Executor。

若工作同时包含 Authority 决策和实现，必须先由 Owner 冻结 Authority / Implementation Readiness，再仅委托有界 mechanical implementation；禁止把混合包整体交给 Executor 自行补语义。

## 5. 允许委托的 capability gap

只有 Owner 当前环境确实缺失执行所需 capability 时，才允许向合适的 Executor Profile 委托 bounded mechanical execution。

当前 canonical reasons：

- `LOCAL_CHECKOUT_REQUIRED`
- `REPOSITORY_FILE_MUTATION_REQUIRES_LOCAL`
- `LOCAL_BUILD_REQUIRED`
- `LOCAL_TEST_ENV_REQUIRED`
- `LOCAL_RUNTIME_REQUIRED`
- `LOCAL_HARDWARE_REQUIRED`
- `AUTHENTICATED_PROJECTV2_UNAVAILABLE_TO_OWNER`
- `OWNER_TOOLING_CAPABILITY_GAP`

这些 code 描述缺失 capability，不是角色、运行位置或模型。

一个本地 Owner 若已具备 capability，必须记为 `owner_capability=available`，不得因历史习惯继续委托。

委托只转移 mechanical execution，不转移 Authority。

## 6. Delegation Necessity Record

任何 bounded work 被准入为 **Executor-ready** 之前必须形成机器可判定记录：

- `authority_role`：enabled canonical Owner Profile；
- `work_nature`：`authority | owner-executable | local-execution`；
- `required_capability`；
- `owner_capability`：`available | unavailable`；
- `delegation_required=true`；
- `delegation_reason`：第 5 节 canonical code；
- `executor_profile`：enabled canonical Executor Profile；
- `evidence`：证明 capability gap 的 GitHub/tool/error/环境事实指针。

`runtime_location / client / provider / model / workspace` 不是 Authority 字段，不得替代 `authority_role`，也不能单独证明 delegation 必要。

legacy alias 只允许作为历史输入；Machine Gate 必须先经 Role API 归一化，Decision/evidence 输出只允许 canonical Profile IDs。

缺任一必需字段、role/profile 未启用、family 错误、capability/reason 不匹配或 evidence 为空，都必须 fail-closed。

## 7. Machine Gate

示例：

```text
python tools/ai-governance/check_owner_delegation_gate.py \
  --authority-role OWNER.ENGINEERING \
  --work-nature local-execution \
  --required-capability local-build \
  --owner-capability unavailable \
  --delegation-reason LOCAL_BUILD_REQUIRED \
  --executor-profile EXECUTOR.DEVELOPER \
  --evidence "Issue #N / exact local-build requirement"
```

只有 `ALLOW [ODG0]` 才能把 bounded mechanical work **准入为 Executor-ready**。这不是 Owner 对某个具体 Worker 的逐人 dispatch，也不会直接生成 Assignment。

BLOCK 时 Owner 必须选择：

- 自己直接执行；
- 重新拆分 Authority 与 mechanical implementation；
- 证明真实 capability gap 后重新评估；
- 记录真实技术阻断。

不得通过改写任务名称、创建 successor、Execution Package、“Assist”、更换运行位置/客户端/模型绕过 Gate。

## 8. 与 Task Pool / Native-v2 lifecycle 的关系

- Delegation Gate 不建立第二 Queue/DB/Store/FSM/Authority；
- Task Pool / Claim / Assignment / Result / Disposition / Acceptance 继续由 canonical GitHub machine facts 负责；
- Delegation Gate 只回答“该 bounded mechanical execution 是否确需 Executor”；
- Owner 在 Gate 通过后负责定义/冻结 Task、Scope、dependencies、priority、DoD 并把任务准入 READY；
- eligible Executor 只对 Owner-admitted READY Task Pool 做 deterministic eligibility/order，然后 mechanically Claim；
- **Assignment 是 Claim 成功后的 execution-instance / lease fact，不是 Owner 逐 Worker 派单事实**；
- Claim 成功不能反向证明 delegation 合法；Delegation Necessity 必须先于 Executor-ready execution；
- Owner Pending Intake 优先于新的 outbound delegation；
- Owner 自己完成 Owner Authority，不进入 Executor lifecycle；只有明确拆出的无 Owner Authority mechanical 子任务才可进入 READY/Claim/Assignment lifecycle。

## 9. Agent identity 与 Executor Profile 严格分离

Executor Profile 是 capability/role semantic，不是 runtime instance identity。

- `executor_profile` 来自 Project Role Manifest / Work Control / Assignment；
- `runtime_instance_id` / `agent_id` 标识本次运行实例；
- 任何本地机器名、客户端名、实例昵称不得用来推断 `EXECUTOR.DEVELOPER`；
- Executor Profile 变化与 runtime instance 变化是两个独立维度；
- Claim/lease/session ownership 必须继续绑定具体 runtime identity，不能用 Profile ID 代替实例 ID。

## 10. 负向场景

以下必须 FAIL：

- Product Owner 把产品设计决策交给 Executor；
- Architecture Owner 把 ADR/Implementation Readiness 交给 Executor；
- Delivery Owner 当前可直接做 WBS/Ready planning 却派 Executor；
- 本地 Delivery Owner 被错误要求先取得 Developer execution packet 才能做 WBS/DAG/Ready/调度；
- Engineering Owner 当前可直接 Review/merge/close 却派 Executor；
- Quality Owner 把验收结论交 Executor 自证；
- 仅因 `local` 推断为 Executor；
- 仅因 `remote` 推断为 Owner；
- 仅因模型/供应商/客户端变化改变 Authority；
- `owner_capability=available` 仍委托；
- capability/reason 不匹配；
- 无 evidence；
- Owner/Executor family 错误或 Profile 未在 Project Role Manifest 启用；
- 使用便利性理由代替 capability gap；
- Owner 直接指定某个 Worker 并把该指派当作普通 Assignment/Authority，绕过 READY -> Claim。

以下允许：

- Delivery Owner 无论本地/远端，直接完成 WBS/DAG/Ready/调度/收口 Authority；
- Engineering Owner 无论本地/远端，直接完成 ADS 工程治理 Authority；
- Owner runtime 确实无 checkout/Qt/C++ 工具链时，将 bounded implementation/build 动作准入给 `EXECUTOR.DEVELOPER`；
- Owner connector 无 ProjectV2/native hierarchy mutation 时，将已冻结字段的机械投影/readback 作为 capability-gap delegation；
- 本地硬件/现场运行验证需要独立 mechanical Executor 时进行有界委托。

## 11. Human / Owner / Executor 闭环

唯一组织链：

`Human -> Owner -> Task / READY Task Pool -> Executor Claim -> Assignment -> Result -> Owner`

Human 只参与目标/边界、Project Role Manifest/assignment 与真正业务/架构/范围/风险/不可逆决策，不作为 Task pointer、Result pointer、Issue/PR/SHA/generation/lease 中转，也不是逐任务“继续”按钮。

Owner 对结果负责；Executor 只执行被授权的 bounded work，不自行决定产品、架构、范围、优先级、依赖、DoD、Acceptance、merge 或下一任务。

## 12. 变更控制

角色语义修改：先更新 #2944，再修改 Catalog/Manifest/API 与相关 Rule。

项目启用角色变化：修改 Project Role Manifest，并同步结构/coverage checker。

legacy alias 变化：只允许修改 Role Catalog compatibility 数据；active Rule 不得新增 legacy 映射副本。

任何新增角色族、第二 Role Catalog、第二 Project Role Manifest、第二 Role API、从 runtime/location 推断角色的实现，都属于架构违规并 fail-closed。
