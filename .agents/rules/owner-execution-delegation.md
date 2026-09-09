# Owner Direct Execution First / Delegation Necessity

> 状态：规范
> 适用角色：HR-01 ~ HR-06、HR-DEV-01
> Authority：#2434 / #2568 / #2557

## 1. 核心原则

负责人不是“派单员”。HR-01~HR-06 对其 Authority 范围内的工作承担两类责任：

1. 决策责任：产品/需求、架构/软件设计、项目交付、工程治理、质量/发布、体验设计等语义与 Gate 由对应 Owner 自己完成，Authority 不得委托给 Developer；
2. 直接执行责任：Owner 当前工具已经能够完成的分析、设计、规划、GitHub 操作、Review、验收、普通 merge/closure、Issue/PR 维护等工作，Owner 必须直接执行，不得仅因为 HR-DEV-01 也能做就转交 Developer。

HR-DEV-01 是本地实现执行资源，不是所有 Owner 的公共秘书或万能执行器。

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
- 其它没有可证明 capability gap 的便利性理由。

## 3. 永不可委托的 Authority 工作

以下工作即使 Developer 具备文本生成、GitHub 或代码能力，也不得把决策责任委托给 HR-DEV-01：

- HR-01：产品定位、Product Version / FR / Feature、产品边界、产品详细设计、需求工程、产品语义验收；
- HR-02：架构设计、ADR、Authority/Schema/服务边界裁决、软件详细设计、Implementation Readiness、架构 Review；
- HR-03：WBS/DAG/依赖/优先级、Project 状态判断、Ready/调度/收口计划、文档治理 Authority；
- HR-04：AI Development System、构建/Git/Validation/Agent 工程规则设计、开发/部署运维工程规则、工程 Review、工程治理决策；
- HR-05：Acceptance 设计、质量 Review、安全合规验证判定、Go/No-Go、发布判定；
- HR-06：信息架构、UX/UI、页面/交互设计、低/高保真原型、设计系统、图标/图元/视觉资产、Experience Review / Experience Acceptance；
- 任意 Owner 的 Review/Decision/Disposition/Acceptance/merge authorization 等 Authority 动作。

若一个工作同时包含 Authority 决策和本地实现，必须先由 Owner 完成并冻结 Authority/Implementation Readiness，再只把有界机械实现部分委托 Developer；禁止把混合包整体下放并让 Developer 自行补语义。

## 4. 允许委托 Developer 的能力缺口

只有完成工作确实需要 Owner 当前环境不可提供的执行能力时，才允许委托 HR-DEV-01。canonical reason 仅允许：

- `LOCAL_CHECKOUT_REQUIRED`：需要真实本地 checkout/worktree/git scene；
- `REPOSITORY_FILE_MUTATION_REQUIRES_LOCAL`：该变更必须在本地工程工作区完成，Owner 当前连接器不能安全/完整完成；
- `LOCAL_BUILD_REQUIRED`：需要 `build.cmd` / 本地编译工具链；
- `LOCAL_TEST_ENV_REQUIRED`：需要本地测试环境、依赖或受控 fixture；
- `LOCAL_RUNTIME_REQUIRED`：需要启动 Designer/Runtime/服务或运行期验证；
- `LOCAL_HARDWARE_REQUIRED`：需要板卡、设备、现场或硬件接口；
- `AUTHENTICATED_PROJECTV2_UNAVAILABLE_TO_OWNER`：Owner 当前工具没有 ProjectV2/native hierarchy 所需 authenticated mutation/readback；
- `OWNER_TOOLING_CAPABILITY_GAP`：其它明确、可复现的 Owner 工具能力缺口；必须给出具体 evidence，不能作为泛化兜底。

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

缺任一字段，或字段互相矛盾，必须 fail-closed。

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

BLOCK 时 Owner 必须选择：

- 自己直接执行；
- 重新拆分 Authority 与 mechanical implementation；
- 证明真实 capability gap 后重新评估；
- 若属于真实技术阻断则记录 technical block。

不得通过改写任务名称、创建 successor、Execution Package 或“Assist”绕过本 Gate。

## 7. 与 Native-v2 的关系

- 本 Gate 不建立第二 Queue/DB/Authority；
- Global Ready Queue / Claim / Result / Disposition / Acceptance 继续唯一由 Native-v2/GitHub canonical facts 负责；
- 本 Gate 只判断“是否有必要把 Owner 工作委托给 HR-DEV-01”；
- Developer Claim 成功也不能反向证明 delegation 合法；Delegation Necessity 必须先于 Developer Ready/dispatch；
- Owner Pending Intake 仍优先于所有 outbound dispatch；
- HR-06 与 HR-01~HR-05 使用同一 Pending Intake、Authority parser 和 Delegation Gate，不建立体验侧第二控制面。

## 8. 负向场景

以下必须 FAIL：

- HR-01 将产品/需求设计直接交 HR-DEV-01；
- HR-02 将架构/软件详细设计/ADR/Implementation Readiness 决策交 HR-DEV-01；
- HR-03 当前可直接做 WBS/Ready planning/文档治理却派 Developer；
- HR-04 当前 connector 可直接 Review/merge/close 却派 Developer；
- HR-05 把质量/安全合规/发布验收结论交 Developer 自证；
- HR-06 将 UX/UI/原型/设计系统/视觉资产/体验验收 Authority 整包交 HR-DEV-01；
- `owner_capability=available` 仍委托；
- capability/reason 不匹配；
- 无 evidence；
- executor 不是 HR-DEV-01；
- 使用“方便/省事/Agent能做”等非 canonical reason。

以下允许：

- Owner 无本地 checkout/Qt/C++ 工具链，已经冻结设计后的代码实现+`build.cmd` 验证委托 HR-DEV-01；
- HR-06 已冻结页面/交互/视觉规格后，将需要本地 Qt/QML 工程修改和运行验证的实现部分委托 HR-DEV-01；
- Owner connector 无 ProjectV2/native hierarchy mutation，而任务只要求已冻结字段的机械投影与 exact readback；
- 本地运行/硬件/现场验证。
