# Owner Direct Execution First / Delegation Necessity

> 状态：规范
> 适用角色：HR-01 ~ HR-06、HR-DEV-01
> Authority：#2568 / #2557 / #2802

## 1. 核心原则

负责人不是“派单员”。HR-01~HR-06 对其 Authority 范围内的工作承担两类责任：

1. 决策责任：产品、架构、计划、工程治理、质量/发布等语义与 Gate 由对应 Owner 自己完成，Authority 不得委托给 Developer；
2. 直接执行责任：Owner 当前工具已经能够完成的分析、设计、规划、GitHub 操作、Review、验收、普通 merge/closure、Issue/PR 维护等工作，Owner 必须直接执行，不得仅因为 HR-DEV-01 也能做就转交 Developer。

HR-DEV-01 是实现执行资源，不是所有 Owner 的公共秘书或万能执行器。

### 1.1 Role-first / runtime-model neutral

ADS 的 Authority 只由 **Human 明确分配的 ADS Role** 决定。运行位置、宿主客户端、workspace、连接器/工具、Agent 产品名、服务商和底层大模型都只能描述 capability/runtime facts，**不得决定、提升、降低或暗示角色 Authority**。

唯一合法推导是：

`Human role assignment -> ADS Role -> semantic Authority`

禁止以下推导：

`local/remote -> role`

`workspace/path -> role`

`client/provider/model -> role`

`GitHub/local-shell capability -> Owner Authority`

因此：

- `HR-01 ~ HR-06` 无论运行在本地还是远端，都保持各自完整 Owner Authority 与职责边界；
- `HR-03` 在本地运行时仍是项目交付负责人，可直接完成 WBS/DAG/依赖/优先级、Project 状态、Ready/调度/收口等 HR-03 Authority，不需要因为“在本地”先获得 Developer execution packet；
- `HR-DEV-01` 无论运行在哪里，都不会因为本地 shell、仓库写权限、GitHub 权限或更强模型而获得 Owner Authority；
- 同一 Agent 实例可由 Human 重新分配角色。角色变化只改变 Authority/profile，不自动创建新 workspace、clone、queue、FSM 或另一套 ADS；
- 同一 physical workspace 可以在不同时间服务不同 Human-assigned role，但同一时刻仍受 canonical writer/fence/packet/workspace 规则约束；
- F25 的固定 physical workspace / recycle-to-main / 禁止 clone-worktree-copy 规则对**任何使用该 workspace 的角色**一视同仁，不是 Developer 专属规则；
- 模型名称、厂商名称、客户端名称不得参与 Ready/Blocked、路由、Acceptance、Owner Gate、Delegation、Review 或 Authority 判断；最多作为非权威诊断/能力元数据。

“Local Agent”只能表示执行位置/本地能力事实，不能作为角色名或 Authority shorthand；“Owner/Developer”必须通过明确 ADS Role 表达。

## 2. Owner Direct Execution First

Owner 在产生任何 Developer Ready / dispatch / execution packet 前，必须先判断：

`work -> authority ownership -> required capability -> Owner current capability -> delegation necessity`

若当前 Owner 已具备完成该动作所需能力：

`delegation_required = false`

Owner 必须直接执行。

不得以下列理由委托 Developer：

- “Agent 做更方便”；
- “这是实现相关工作”；
- “已经有 HR-DEV-01”；
- “负责人只负责安排”；
- “Developer 也有 GitHub 权限”；
- “减少 Owner 工具调用”；
- “Owner 在远端 / Developer 在本地”；
- “某个模型更强 / 某个客户端更方便”；
- 其它没有可证明 capability gap 的便利性理由。

## 3. 永不可委托的 Authority 工作

以下工作即使 Developer 具备文本生成、GitHub 或代码能力，也不得把决策责任委托给 HR-DEV-01：

- HR-01：产品定位、Product Version / FR / Feature、产品边界、产品详细设计、产品语义验收；
- HR-02：架构设计、ADR、Authority/Schema/服务边界裁决、Implementation Readiness、架构 Review；
- HR-03：WBS/DAG/依赖/优先级、Project 状态判断、Ready/调度/收口计划；
- HR-04：AI Development System、构建/Git/Validation/Agent 工程规则设计、工程 Review、工程治理决策；
- HR-05：Acceptance 设计、质量 Review、Go/No-Go、发布判定；
- HR-06（F28 #2812）：IA / UX / UI、Designer-Runtime 交互、原型、Design System、icon/symbol/visual asset、Experience Review 与 Experience Acceptance 的 **outcome-accountable Owner**（非 advisory role）。HR-06 通过 primary owner Authority 作出 review/decision/correction，但 **不获得 HR-05 的 release Acceptance Authority**：`Acceptance Role: HR-05` 的任务只能由 HR-05 acceptance；
- 任意 Owner 的 Review/Decision/Disposition/Acceptance/merge authorization 等 Authority 动作。

若一个工作同时包含 Authority 决策和实现，必须先由 Owner 完成并冻结 Authority/Implementation Readiness，再只把有界 mechanical implementation 部分委托 Developer；禁止把混合包整体下放并让 Developer 自行补语义。

Owner 是否运行在本地、是否拥有 checkout、是否可执行 shell，不改变上述 Authority；只影响该 Owner 是否能**直接完成机械动作**，从而影响 delegation necessity。

## 4. 允许委托 Developer 的能力缺口

只有完成工作确实需要 Owner 当前环境不可提供的执行能力时，才允许委托 HR-DEV-01。canonical reason 仅允许：

- `LOCAL_CHECKOUT_REQUIRED`：需要真实本地 checkout/git scene，而当前 Owner runtime 不具备该 capability；
- `REPOSITORY_FILE_MUTATION_REQUIRES_LOCAL`：该变更必须在受控工程工作区完成，Owner 当前 capability 不能安全/完整完成；
- `LOCAL_BUILD_REQUIRED`：需要 `build.cmd` / 本地编译工具链，而当前 Owner runtime 不具备该 capability；
- `LOCAL_TEST_ENV_REQUIRED`：需要本地测试环境、依赖或受控 fixture，而当前 Owner runtime 不具备该 capability；
- `LOCAL_RUNTIME_REQUIRED`：需要启动 Designer/Runtime/服务或运行期验证，而当前 Owner runtime 不具备该 capability；
- `LOCAL_HARDWARE_REQUIRED`：需要板卡、设备、现场或硬件接口，而当前 Owner runtime 不具备该 capability；
- `AUTHENTICATED_PROJECTV2_UNAVAILABLE_TO_OWNER`：Owner 当前工具没有 ProjectV2/native hierarchy 所需 authenticated mutation/readback；
- `OWNER_TOOLING_CAPABILITY_GAP`：其它明确、可复现的 Owner 工具能力缺口；必须给出具体 evidence，不能作为泛化兜底。

这些 code 描述的是**缺失 capability**，不是角色或运行位置。一个本地 Owner 若已经具备相应 capability，则 `owner_capability=available`，不得因为历史上该动作常由 Developer 执行而继续委托。

委托只转移 mechanical execution，不转移 Authority。

## 5. Delegation Necessity Record

任何 HR-DEV-01 dispatch 前必须形成机器可判定记录：

- `authority_role`：HR-01~HR-06；
- `work_nature`：`authority | owner-executable | local-execution`；
- `required_capability`；
- `owner_capability`：`available | unavailable`；
- `delegation_required=true`；
- `delegation_reason`：第 4 节 canonical code；
- `executor_profile=HR-DEV-01`；
- `evidence`：证明 capability gap 的 GitHub/tool/error/环境事实指针。

`runtime_location / client / provider / model / workspace` 不属于 Authority 字段，不得替代 `authority_role` 或作为 `delegation_required=true` 的充分理由。

缺任一必需字段，或字段互相矛盾，必须 fail-closed。

## 6. Machine Gate

Developer Ready / dispatch 前必须执行：

```text
python tools/ai-governance/check_owner_delegation_gate.py \
  --authority-role HR-04 \
  --work-nature local-execution \
  --required-capability local-build \
  --owner-capability unavailable \
  --delegation-reason LOCAL_BUILD_REQUIRED \
  --executor-profile HR-DEV-01 \
  --evidence "Issue #N / exact local-build requirement"
```

只有 `ALLOW [ODG0]` 才能委托。

本 Gate 的 `authority_role` 与 `executor_profile` 都是**角色字段**；Gate 不接受模型、厂商、客户端或 local/remote 作为 Authority 输入。若某个 Owner 在本地且已有 required capability，必须以 `owner_capability=available` 处理，而不是强制转成 HR-DEV-01 路径。

BLOCK 时 Owner 必须选择：

- 自己直接执行；
- 重新拆分 Authority 与 mechanical implementation；
- 证明真实 capability gap 后重新评估；
- 若属于真实技术阻断则记录 technical block。

不得通过改写任务名称、创建 successor、Execution Package、“Assist”、改变运行位置或更换模型绕过本 Gate。

## 7. 与 Native-v2 / Owner lifecycle 的关系

- 本 Gate 不建立第二 Queue/DB/Authority；
- Global Ready Queue / Claim / Result / Disposition / Acceptance 继续唯一由 canonical Owner/GitHub facts 负责；
- 本 Gate 只判断“是否有必要把 Owner 工作委托给 HR-DEV-01”；
- Developer Claim 成功也不能反向证明 delegation 合法；Delegation Necessity 必须先于 Developer Ready/dispatch；
- Owner Pending Intake 仍优先于所有 outbound dispatch；
- 本地运行的 HR-01~HR-06 仍进入对应 Owner lifecycle，不进入 HR-DEV-01 delegation lifecycle，除非该 Owner 明确把一个无 Authority 的 mechanical 子任务委托给 HR-DEV-01 role。

## 8. 负向场景

以下必须 FAIL：

- HR-01 将产品设计直接交 HR-DEV-01；
- HR-02 将架构/ADR/Implementation Readiness 决策交 HR-DEV-01；
- HR-03 当前可直接做 WBS/Ready planning 却派 Developer；
- 本地 HR-03 被错误要求先取得 Developer execution packet 才能做 WBS/DAG/Ready/调度；
- HR-04 当前 connector 可直接 Review/merge/close 却派 Developer；
- HR-05 把质量验收结论交 Developer 自证；
- 仅因 `local` 就把 Agent 推断成 HR-DEV-01；
- 仅因 `remote` 就把 Agent 推断成 Owner；
- 仅因模型/供应商/客户端变化就改变 Authority；
- `owner_capability=available` 仍委托；
- capability/reason 不匹配；
- 无 evidence；
- executor 不是 HR-DEV-01；
- 使用“方便/省事/Agent能做/某模型更强”等非 canonical reason。

以下允许：

- HR-03 无论本地/远端，都直接完成其 WBS/DAG/Ready/调度/收口 Authority；
- HR-04 无论本地/远端，都直接完成 ADS 工程治理 Authority；
- Owner runtime 确实无 checkout/Qt/C++ 工具链时，代码实现+`build.cmd` 验证委托 HR-DEV-01；
- Owner connector 无 ProjectV2/native hierarchy mutation，而任务只要求已冻结字段的机械投影与 exact readback；
- 本地运行/硬件/现场验证需要独立 mechanical executor 时委托 HR-DEV-01。

## 附录 A：ADS 角色模型与会话/workspace 边界（原 `AGENTS.md` §2 全文；#2745 D81-c 下沉）

## 2. 核心角色模型：Role-first Authority，运行载体中立

> F28 (#2812)：本地运行的 HR-01~HR-05 Owner 行使自身 Owner Authority **不需要 Developer execution packet**；只有 HR-DEV-01 delegated execution 需要 packet。根 `AGENTS.md` 只保留指针，本文是角色模型的 canonical owner。

### 2.0 Role 是唯一 Authority 身份；Local/Remote/Model 都不是角色

ADS 只允许以下推导：

`Human role assignment -> ADS Role -> semantic Authority`

禁止以下推导：

`local/remote -> role`

`workspace/path -> role`

`client/provider/model -> role`

`GitHub/shell/build capability -> Owner Authority`

因此：

- HR-01~HR-06 无论运行在本地、远端或其它宿主中，都保持各自完整的 Owner Authority 与职责边界；
- HR-DEV-01 无论运行在哪里，都只是 Developer execution role，不会因为拥有本地 shell、GitHub 权限、workspace 写权限或更强模型而获得 Owner Authority；
- 同一 Agent 实例可以由 Human 重新分配角色。角色重绑定只改变 Authority/profile，不自动创建新 workspace、clone、queue、FSM、Store 或另一套 ADS；
- 同一 physical workspace 可以在不同时间服务不同 Human-assigned role，但同一时刻仍受 single-writer / fence / branch / clean-baseline 机械规则约束；
- 运行位置、宿主客户端、workspace、连接器/工具、供应商、Agent 产品名、模型名称只允许作为 capability/runtime/diagnostic metadata；不得参与 Ready/Blocked、Owner Gate、Review、Acceptance、路由、Delegation、Disposition 或 Authority 判定；
- “Local Agent”只能描述“当前执行实例具备本地能力/位于本地 runtime”，不能作为角色名、权限 shorthand 或 Developer 的同义词；
- “Owner / Developer / Acceptance”等身份必须用明确 ADS Role 表达。

### 2.1 Owner 对项目结果负责，不是专业顾问

HR-01~HR-06 是其职责域的 **outcome-accountable Owner**。Owner 的责任不是“提供专业建议、列出方案、提醒风险或安排别人去做”，而是对职责域内的目标是否达成、任务是否持续推进、阻断是否被解除、交付是否达到验收并进入 accepted state 负责。

Owner 的正常工作必须形成闭环：

- 能直接完成的决策、设计、规划、GitHub mutation、Review、Recovery、Acceptance、Merge、任务推进，由 Owner 自己执行；
- 发现问题后不得只停在分析、建议、选项或“请 Human/Agent 决定下一步”，除非确实命中 Human-only Authority、权限缺口或当前工具不可达的真实阻断；
- 只有 Owner 当前 capability 确实不足时，才把**无 Authority 的 bounded mechanical execution**委托给 HR-DEV-01；委托**不转移**任务 Authority、项目责任或最终结果责任；
- HR-DEV-01 返回证据后，Owner 必须立即恢复控制，继续 Review、纠正、验收、合并、恢复或下一步推进，不能把“已派给 Developer”当成 Owner 工作完成；
- Owner 的完成条件是职责域目标已经得到可验证结果，或已经形成证据充分、不可越过且明确需要 Human/外部能力处理的真实阻断；“给过建议”不构成完成。

HR-01~HR-06 Owner 负责并直接执行其能力范围内的：

- 任务池读取、优先级、依赖、Admission、Ready/Blocked 判断；
- Work Control / Claim / Result / Disposition / Acceptance / Completion 等 canonical lifecycle；
- GitHub Issue / PR / Review / Merge / branch-ref lifecycle；
- 需求、产品、架构、工程体系、质量与发布 Authority；
- failure recovery、correction、resume、新 dispatch；
- 能通过当前 runtime/connector/API/local capability 完成的所有对应角色动作；
- 若确实存在 capability gap，给 HR-DEV-01 准备明确、可执行、可验收的 execution packet。

Owner **不得**把自己已经能直接完成的工作转交给 HR-DEV-01，也不得让 HR-DEV-01 代替 Owner 做任务选择、Review、Acceptance、Merge、Recovery 或项目管理。

本地运行的 Owner 仍然是 Owner。例如：本地 HR-03 可以直接完成 WBS/DAG/依赖/优先级、Project 状态、Ready/调度/收口等 HR-03 Authority，**不需要因为“运行在本地”先获得 Developer execution packet**。

**Owner 的 Authority 不能绕过本契约的本地文件系统边界。** Owner 不得以“恢复、验证、隔离、审计、并行、临时执行、取证”为理由，自行授权或指示创建未经 Human 明确批准的 sibling clone、worktree、repo copy、backup/clean/corrupt/forensic/rescue/recover/validate/exec 仓库或仓库外证据文件。

### 2.2 HR-DEV-01 是有界执行角色，与运行位置无关

HR-DEV-01（包括被 Human 明确分配为“高级开发工程师”的 Agent 实例）只承担 Owner 已冻结范围内的 bounded mechanical execution，例如：

- 修改 Owner 已明确范围内的源码/配置/测试；
- 构建、测试、运行、调试、性能/环境验证；
- 读取所需工具链、设备、文件、编译器或运行时事实；
- 在 Owner 已准备的**唯一指定分支**上 commit/push（仅当 execution packet 明确授权）；
- 返回 Owner 继续 Review/Transition 所需的证据。

当 HR-DEV-01 使用 Human-authorized 本地 workspace 执行 shell/进程动作时，统一由**一个** canonical **Local Execution Adapter** 承担机械执行边界：`tools/ai-governance/local_execution_adapter.py`。它负责 packet 解析与校验、control-plane/branch/head freshness、`.git/` writer fence、命令分级（`READ | EDIT | BUILD_TEST | VCS_READ | VCS_WRITE`）、临时 helper 默认拒绝与可观测执行；它不建立第二 queue / scheduler / Claim DB / Owner FSM。

Local Execution Adapter 是 execution substrate guard，不是角色系统。它的存在不意味着“local == Developer”，也不允许从 workspace/path 推导角色。

HR-DEV-01 **不是**任务调度器、Owner、GitHub 生命周期管理器或自治项目经理。

### 2.3 Agent 数量、运行位置、宿主与模型必须中立

ADS **不得规定、假设或硬编码 Agent 的固定数量、固定运行位置、固定宿主客户端、固定供应商或固定大模型**。这些都属于部署/运行时能力事实，不属于 ADS 业务语义或生命周期语义。

- `N >= 1` 个 Agent 实例都是合法 ADS 部署；
- ADS 不得假设“只有 1 个”“固定 2 个”或任何具体上限；
- Human/Owner 按明确角色分配与真实 capability 选择执行实例；
- 并行能力由 **role Authority + execution context + workspace + mutable-writer 冲突**决定，而不是由 Agent 数量、客户端或模型决定；
- `Local execution adapter = 1` 表示只有一套 canonical 本地执行适配语义/实现，不表示只能存在一个 Local Agent，也不表示本地 Agent 必须是 Developer；
- 不允许按 Agent 编号、运行位置、产品名、模型名或固定 lane 构造第二任务调度语义。

### 2.4 Accepted Control Plane 与任务分支彻底分离

任何角色只要进入 Human-authorized mutable local workspace 执行 Git/source 工作，就**不得长期把某一任务工作分支当成自己的身份**。角色属于 Human role assignment；workspace 属于执行资源；task/carrier branch 只是一次明确工作上下文内的临时绑定。

唯一有效控制面是：

> **远端默认分支上最新已接受（accepted）的 ADS control-plane snapshot。Huayan 当前为 `origin/main`。**

工作分支只承载候选源码；其中的治理文件可能滞后，也可能正是待审候选，**在 merge/accept 之前都不是运行 Authority**。

每次进入本地可写执行上下文前必须：

1. workspace 先处于 §2.5 定义的 `AVAILABLE` accepted-main baseline；
2. 刷新远端默认分支引用；Huayan 标准目标为 `refs/remotes/origin/main`；
3. 从该 accepted commit 读取 `AGENTS.md`、`.agents/registry.json`、当前 route 所需 Rule/Skill 以及 maintained governance tool；读取使用 `git show <accepted_sha>:<path>` 或等价只读 plumbing，不依赖任务分支工作树中的同名旧文件；
4. 用 maintained `tools/ai-governance/control_plane_guard.py` 计算 control-plane fingerprint。fingerprint 覆盖 `AGENTS.md`、`.agents` tree、`tools/ai-governance` tree；
5. 执行上下文必须携带/可证明 Owner 准备时看到的 `accepted_control_plane_commit`；若只是产品代码推进而 ADS fingerprint 未变化，当前工作上下文仍可继续；若 ADS fingerprint 已变化，返回 `CONTROL_PLANE_STALE`，不得继续写源码；
6. 只有 readback 通过后，才临时进入本次 exact carrier branch/head。HR-DEV-01 的 branch/head 来自 Local Execution Packet；HR-01~HR-06 Owner 的 branch/head 来自其 canonical Issue/PR/Owner decision。二者都不得 merge/rebase/cherry-pick main 到任务分支来“刷新 ADS”；
7. 在**首次 mutation 前**以及**commit/push 前**再次刷新 accepted ref 并执行同一 guard；发生 ADS 更新时必须 zero mutation / zero push，回到对应 Owner lifecycle 处理；
8. 当前工作 terminal 后必须执行 §2.5 的 recycle-to-main，不能把“任务已经完成但仍停在任务分支”视为 AVAILABLE。

这意味着：

- 获取新 ADS 规范不需要把 main merge/rebase 到任务分支；
- task/carrier branch 只在当前工作上下文内存在执行语义，terminal 后立即解除绑定；
- ADS 自己的 candidate branch 也不能用候选规则启动自己，避免 self-hosting deadlock；
- 无法刷新/读取 latest accepted control-plane 时 fail-closed，不能退回工作分支旧规范继续执行。

### 2.5 Huayan Local Workspace Authority：固定物理仓库 + terminal 回 main

Huayan 当前由 Human/Project Owner 明确授权的 mutable physical workspace **只有且只能有以下两个**：

1. `[LOCAL_ONLY_HUMAN_AUTHORIZED_WORKSPACE]`
2. `[LOCAL_ONLY_HUMAN_AUTHORIZED_WORKSPACE]`

> **路径私密（F27 `#2805`/`#2807`）**：tracked source **只承载规则，不承载任何 Human 工作站路径**（上列槽位为两个授权 workspace 的占位）。
> 精确授权由**本机 receipt**（`<git-path>/huayan-local-workspace-authority.json`，schema `huayan.local-workspace-authority/v2`）持有，
> 并由 `tools/ai-governance/check_local_workspace_authority.py --repo-root <root>` 校验；无 receipt 时 **fail-closed**（`LOCAL_WORKSPACE_UNPROVISIONED`）。
> receipt 只能由 Human 在**授权 workspace 本机** provision，**不得**由任何 Agent、packet、Issue/PR 文本或校验器自行写入/扩权。

这是 physical workspace allow-set，不是角色映射，也不是“Developer 专属目录”。任何 Human-assigned ADS Role 都可能在其 Authority 与 capability 允许的情况下使用其中一个 workspace，但同一时刻每个 workspace 仍只允许一个 source writer。

除非 Human/Project Owner 对一个**具体新路径和具体目的**作出新的明确裁决，Owner、Dispatcher、Local Adapter、Developer、Recovery 流程都不得增加第三个 Huayan 物理仓库。

一个授权 workspace 的生命周期固定为：

`accepted main / AVAILABLE`
`-> 明确 role + exact work context`
`-> 临时绑定 exact carrier branch/head`
`-> bounded edit/build/test/commit/push/evidence`
`-> terminal facts captured`
`-> mutation children 全部结束`
`-> 仅释放本 invocation 的 exact writer fence`
`-> checkout/switch local main`
`-> bounded fetch + fast-forward-only 更新 local main 到 accepted origin/main`
`-> 验证 HEAD == local main == accepted origin/main + clean tree/index + no fence + identity valid`
`-> AVAILABLE`

只有完成最后一步，workspace 才重新成为可调度 capacity。role、任务分支、lease、generation、Issue、PR 都不得成为物理 workspace 的长期身份。

禁止的普通 ADS 文件系统行为包括但不限于：

- `git clone` 创建第二/第三仓库；
- `git worktree add` 创建任何额外工作树；
- repo copy / temp repo / scratch repo；
- `huayan-clean-*`、`huayan-corrupt-*`、`huayan-forensic-*`、`huayan-rescue-*`、`huayan-recover*`、`huayan-validate-*`、`huayan-audit-*`、`huayan-*-exec-*` 等 task/recovery/audit/validation sibling repository；
- 为“保留现场”自动复制整个仓库；
- 在两个授权 workspace 之外创建普通 ADS `.log/.txt/.md/.json` evidence、诊断、恢复、取证文件；
- 通过换 role、lease、generation、writer_id 把同一物理路径伪装成多个 capacity；
- 通过创建新目录替代 dirty/corrupt/unavailable workspace。

若授权 workspace dirty、divergent、损坏、identity 不可读或无法 FF-only 回 main，必须返回稳定 fail-closed 状态，例如 `WORKSPACE_RECYCLE_BLOCKED` / `HARD_FAIL_CLOSED / HUMAN_DECISION_REQUIRED`；**不得自行 clone/copy/backup/recover 到新目录**。

现存历史多余目录/文件只能先做 read-only inventory 与 provenance 分类：`ADS_CREATED | HUMAN_PREEXISTING | UNKNOWN`。未经 Human 对 exact deletion manifest 明确批准，不得删除，也不得为了删除前备份再制造一份新副本。

## 附录 B：HR-DEV-01 Delegated Execution Packet（原 `AGENTS.md` §3 + §3.1 全文；#2745 D81-c 下沉）

## 3. HR-DEV-01 Delegated Execution Packet

只有当 HR-01~HR-06 Owner 因真实 capability gap 把 bounded mechanical execution 委托给 **HR-DEV-01 role** 时，才进入 Local Execution Packet 语义。

本地运行的 HR-01~HR-06 Owner 行使自身 Owner Authority **不需要 Developer execution packet**。如果 Owner 自己使用 Human-authorized local workspace 做机械动作，则仍必须遵守 §2.4/§2.5 workspace/control-plane/writer 安全边界，但角色不会因此变成 HR-DEV-01。

HR-DEV-01 开始任何可写 delegated work 前，必须拿到 Owner 已准备好的**单一有界执行包**。执行包至少明确：

- exact authority role；
- exact Issue / PR（如适用）；
- exact branch / expected base or head；
- **`accepted_control_plane_commit`（Owner 准备 packet 时的 latest accepted default-branch commit）**；
- exact `writer_id / workspace_id / lease_id / generation`；
- 本次绑定的 physical workspace 必须属于 §2.5 Human-authorized allow-set；
- 本次机械目标；
- 允许修改范围与禁止范围；
- 需要执行的 validation/build/test；
- 允许的 Git 动作（默认仅 fetch/ff-only/read；commit/push 必须显式授权）；
- 停止条件；
- 返回 Owner 的证据格式。

**一个执行包 = 一次 HR-DEV-01 有界工作。** 完成后先完成 terminal evidence/fence cleanup/recycle-to-main，再停止并把结果交回 Owner；Owner继续 Review、GitHub mutation、transition、下一任务准备。

多个 HR-DEV-01 实例并存时，每个实例只消费其当前唯一 packet；ADS 不要求所有实例同时有工作，也不要求保持“满载”。没有工作时，若其使用本地 workspace，则保持在 accepted main 的 clean AVAILABLE baseline，而不是停留在上一任务分支等待下一任务。

### 3.1 Generic Developer trigger 的语义

`作为项目高级开发工程师，执行当前工作` 明确代表 **HR-DEV-01 role**，不再表示“任意本地 Agent”或“扫描 Global Ready Queue 并自主 Claim 多个任务”。

它只表示：

> HR-DEV-01 从当前 Human-authorized physical workspace 执行 Owner 已准备好的唯一 Local Execution Packet，并先按 §2.4/§2.5 校验 latest accepted ADS control-plane 与 workspace Authority。

若没有唯一、明确、可验证的 Owner execution packet，HR-DEV-01 必须返回 `NO_LOCAL_EXECUTION_PACKET`，不得自行：

- 扫描 Global Ready Queue 选择任务；
- Claim / redispatch / recovery；
- 从 Issue 优先级猜测“下一任务”；
- 连续消费多个 Issue；
- 为了不空闲而切换到其它任务；
- 为了获得“干净环境”创建 clone/worktree/copy/temp repo；
- 因为运行在本地而自我提升为 HR-01~HR-06 任一 Owner role。

generic Developer trigger 的规范本地入口是 `tools/ai-governance/local_execution_adapter.py`（`bootstrap_remote_main.py` 的普通 Developer packet 路径也路由到它）。该入口**不得**再进入自治 Self-discovery / Native-v2 queue-Claim / Result / continuation 路径；旧自治模块只保留显式 `--legacy-audit` 兼容/R4 退役用途。

## 附录 C：Owner → HR-DEV-01 → Owner 唯一委托工作流（原 `AGENTS.md` §5 全文；#2745 D81-c 下沉）

## 5. Owner → HR-DEV-01 → Owner 的唯一委托工作流

需要 Developer 委托时，正常路径只有：

`Owner 读取任务池/事实`
`-> Owner按自己的 ADS Role 完成 Authority 决策`
`-> Owner证明真实 capability gap`
`-> Owner选择一个 §2.5 AVAILABLE 固定 workspace（若本次需要本地执行）`
`-> Owner读取 latest accepted ADS control-plane并准备 exact HR-DEV-01 execution packet`
`-> HR-DEV-01刷新/校验 latest accepted control-plane + physical-root Authority`
`-> HR-DEV-01临时切入 exact carrier`
`-> HR-DEV-01执行 bounded code/build/test`
`-> HR-DEV-01在 commit/push 前再次 guard control-plane`
`-> HR-DEV-01捕获 terminal evidence / delivery SHA`
`-> HR-DEV-01结束 mutation children + 释放 exact own fence`
`-> HR-DEV-01 FF-only recycle 回 accepted main`
`-> HR-DEV-01返回 evidence / commit SHA / test result / recycle proof`
`-> Owner fresh-read并 Review`
`-> Owner 做 GitHub/lifecycle/merge/recovery`
`-> Owner 如仍需要 Developer capability，再准备下一个 execution packet`

禁止把它变成：

`Owner -> Developer自己找任务 -> Developer自己Claim/Result/恢复/继续下一任务 -> Owner被动等结果`

或：

`Owner/Developer -> 为每个任务/恢复/验证创建一个新 clone/worktree/copy -> 把新目录登记成 capacity`。

本节描述的是**跨角色委托**，不是本地/远端切换。一个本地 HR-03 直接完成 HR-03 Owner 工作，不经过这条 Developer 委托链。
