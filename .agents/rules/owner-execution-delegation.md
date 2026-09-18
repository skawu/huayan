# Owner Direct Execution First / Delegation Necessity

> 状态：规范
> 适用角色：HR-01 ~ HR-05、HR-DEV-01
> Authority：#2568 / #2557 / #2802

## 1. 核心原则

负责人不是“派单员”。HR-01~HR-05 对其 Authority 范围内的工作承担两类责任：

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

- `HR-01 ~ HR-05` 无论运行在本地还是远端，都保持各自完整 Owner Authority 与职责边界；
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

- `authority_role`：HR-01~HR-05；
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
- 本地运行的 HR-01~HR-05 仍进入对应 Owner lifecycle，不进入 HR-DEV-01 delegation lifecycle，除非该 Owner 明确把一个无 Authority 的 mechanical 子任务委托给 HR-DEV-01 role。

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
