---
doc_id: ADR-HY-015
title: 统一身份、版本与迁移兼容机制
locale: zh-CN
document_type: architecture-decision-record
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "0.1"
product_baseline: V0.0.0.0
owner: architecture-owner
reviewers:
  - software-design-owner
  - qa-owner
approver: project-owner
approved_on: 2026-08-20
effective_on: 2026-08-20
last_reviewed: 2026-08-20
review_due: null
classification: internal
retention_class: product-lifecycle
source_doc_id: TD04-WBS01-02-UNIFIED-IDENTITY-REFERENCE-SPEC
source_commit: null
supersedes: []
trace_links:
  - "#1315"
  - "#1347"
  - "#1348"
  - "#1349"
  - "#1350"
  - "#1351"
  - "#2192"
  - "#2195"
  - "#1314"
  - "#1345"
  - "ADR-HY-008"
  - "ADR-HY-009"
  - "TD04-WBS01-02-UNIFIED-IDENTITY-REFERENCE-SPEC"
  - "TD04-WBS03-05-VERSION-MIGRATION-COMPATIBILITY"
generated_from: TD04-WBS03-05-VERSION-MIGRATION-COMPATIBILITY
---

# ADR-HY-015：统一身份、版本与迁移兼容机制

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| ADR-HY-015 | 0.1 | 已生效 | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-08-20 | 2026-08-20 |
<!-- DOC-CONTROL:END -->

## 状态

本 ADR 已于 **2026-08-20** 经项目负责人 Owner Gate 批准并正式生效。ADR-HY-015 即日起构成 Huayan 当前架构约束；其字段级/接口级细节继续由 TD-04 WBS-01~05 正式成果承担，ProjectDocument schema-specific 规则继续由 TD-03 唯一拥有。

## 目的

将 TD-04 已完成的统一身份、引用、版本、迁移和兼容机制提升为跨模块、跨版本长期稳定的架构决策，避免 Designer、Runtime、工程服务、资产、发布、迁移工具和后续功能域各自定义 ID、版本关系、升级方式与兼容判定。

本 ADR 记录已经在 TD-04 WBS-01~05 冻结的关键决策及其长期边界，不复制字段级详细设计，不替代 TD-03 ProjectDocument 契约，也不直接实施 Schema/C++/迁移代码。

## 适用范围

适用于 Designer、Runtime、工程、模型、资产、发布、迁移工具及后续功能域之间的稳定身份、版本要求、迁移执行与兼容判定边界。ProjectDocument 的 SchemaVersion、committed revision、unknown-core/extensions 与 schema-specific 兼容规则继续由 TD-03 独立拥有；本文不替代字段级机器契约、C++ 类型或具体迁移实现。

## 目标读者

架构、软件设计、Designer/Runtime、工程与资产、发布与迁移实现、测试验收以及兼容治理人员。

## 背景

Huayan 的 ProjectDocument、模型定义、组件资产、工程实例、RuntimePackage 与 RuntimeInstance 跨越设计、保存、发布、运行和迁移多个生命周期。当前 Existing machine facts 中仍存在自由字符串 ID、多套 `projectId/id/*Id` 表达、版本字段自由字符串、缺少统一迁移执行事实和兼容判定入口等问题。

如果这些问题由各功能域自行解决，将产生以下长期风险：

- 同一对象在不同模块拥有不同身份表达，rename/move/copy/import 后引用失真；
- 产品版本、Schema 版本、资产版本、运行包版本和工程 revision 相互误推导；
- `latest/current` 等隐式版本选择使发布和运行结果不可复现；
- loader 在普通打开过程中静默改字段、重写 ID 或覆盖历史版本；
- 不同模块使用不同兼容等级和 shortcut，导致同一工件在不同路径出现相反结论；
- 迁移失败或结果未知时无法确定事实源，甚至重复产生 target revision/version。

TD-04 WBS-01~05 已通过正式设计收口这些语义。本 ADR 决定把它们作为 Huayan 后续详细设计与实现必须共同服从的架构基线。

## 决策驱动因素

1. 跨 Designer / Runtime / 工程 / 资产 / 发布保持唯一身份语义；
2. rename、copy、fork、import 后的身份和引用变化可确定、可审计；
3. 各版本轴彼此独立但可追踪；
4. 发布与运行必须锁定 exact version，结果可复现；
5. 迁移必须显式、可恢复、不可原地破坏历史事实；
6. 兼容判定必须方向化、场景化、默认拒绝；
7. ProjectDocument schema-specific 规则继续由 TD-03 唯一拥有，避免并列 Authority；
8. 目标设计能够由后续 Schema/C++/Runtime 实现机械落地。

## 备选方案

### 方案 A：继续使用各模块自由字符串 ID，并允许 name/path/URI 参与引用

不采用。该方案无法保证跨模块稳定身份，rename/move 会改变引用含义，copy/import 冲突只能依赖同名、路径或实现约定解决，无法形成统一审计证据。

### 方案 B：统一 UUID，但把 kind/type 与 ID 一起持久化为 `{kind,id}`

不采用。kind 已由字段类型或引用契约表达，重复编码会形成 kind 双写与漂移；稳定身份本身应保持最小、不可携带模块路径或类型语义。

### 方案 C：使用一条全局版本轴统一产品、Schema、资产和 RuntimePackage

不采用。不同对象的发布节奏、兼容语义和生命周期不同；数字相同不代表同一含义。全局版本轴会迫使无关工件联动 bump，并掩盖真正的 source/target evidence。

### 方案 D：允许 `latest/current`、宽松范围或本地已有版本在发布时自动选择

不采用。隐式版本选择使同一工程在不同时间、机器或网络状态下得到不同结果，破坏发布可复现性与运行追踪。

### 方案 E：迁移直接原地修改源对象，由 loader 自动补字段、换版本或重写 ID

不采用。该方案破坏历史事实，难以区分成功、失败和结果未知，也无法满足 TD-03 WBS-04 的 committed revision 原子性。

### 方案 F：兼容性默认允许，只要版本较新/同 MAJOR/能解析即可

不采用。版本号本身不能证明语义兼容；该方案会把 unknown core、未支持版本和缺少规则误判为可写、可发布或可运行。

### 方案 G：采用统一身份、独立版本轴、显式迁移与默认拒绝兼容框架

**采用。** 该方案与 TD-03 ProjectDocument 契约、TD-04 WBS-01~05 已冻结设计一致，能够为后续 Designer、Runtime、资产、发布和机器契约提供唯一输入。

## 决策

### 1. 统一身份模型与 CanonicalId

Huayan 固定区分四类身份轴：

1. **Logical Identity**：模型定义、资产等语义 lineage 的稳定身份；
2. **Version Identity**：`(logicalIdentity, concreteVersion)`，表示该 lineage 的不可变具体版本；不得再造第二个可漂移 version UUID；
3. **Instance Identity**：工程或部署中的具体实例身份；普通 edit/save/rename/move 保持；
4. **Runtime Session Identity**：单次运行会话身份，不进入 ProjectDocument canonical state。

统一稳定 ID 决定为：

```text
CanonicalId := lowercase RFC 9562 UUID textual form
IdentityRef := CanonicalId
```

- 新 canonical entity 使用 UUIDv4；nil UUID 禁止；canonical write 小写；
- `IdentityRef` 是 UUID string，不使用 `{type,id}` / `{kind,uuid}`；
- name、path、URI、package locator、protocol address 不得作为 Huayan canonical internal identity；
- `LocalId` 只允许作为 owner scope 内的可读机器别名，不是跨工程稳定引用；
- engineering `revisionId` 使用 CanonicalId，`sequence` 只表示顺序/CAS，不是身份；
- legacy 自由字符串 ID 只作为受控转换输入，不得直接升级为 canonical identity。

### 2. 稳定引用与临时编辑引用分层

持久化、跨 revision、跨工程/资产边界、发布和运行追踪使用 **IdentityRef** 作为唯一稳定引用。

为满足编辑器内部临时对象、尚未提交 candidate 或 UI selection 的实现需要，允许存在 **TemporaryEditRef**，但其性质固定为实现级、短生命周期引用：

- 仅在单个进程、编辑会话或编辑事务的受控上下文内有效；
- 不属于 CanonicalId / IdentityRef，也不产生新的长期身份 Authority；
- 不得持久化进 ProjectDocument、RuntimePackage、资产包、审计长期事实或跨进程协议作为稳定引用；
- 在形成 committed ProjectDocument revision、发布输入或跨边界引用前，必须解析为 CanonicalId/IdentityRef；
- 若对象尚无法获得稳定引用，只能保持显式 Draft/Unresolved 状态，不得用 name/path/index/temp handle 伪装成稳定引用。

`LocalId` 与 `TemporaryEditRef` 不是同一概念：LocalId 是 owner scope 内可持久化别名；TemporaryEditRef 是编辑实现内部的瞬时句柄。

### 3. rename / move / copy / fork / import 使用显式身份语义

- `RENAME`、同 owner `MOVE`：identity delta = 0；
- `COPY`：只复制 ownership closure；copied root 与 owned descendants 生成新 CanonicalId，并通过完整 `IdentityMap` 重写 closure 内引用；incoming refs 不自动 retarget；shared/external refs 不隐式 vendoring；
- Project Copy：新 Project identity，全部 project-owned identities 重发；
- `FORK`：新 Logical Identity，并保留 source identity + exact source version provenance；
- `IMPORT_REFERENCE` 与 `IMPORT_COPY` 是两种且仅两种 import 语义，不允许 loader 猜测；
- CanonicalId collision = `HardIdentityConflict`；只允许显式 ABORT / REMAP / 严格受限的 REFERENCE_EXISTING；禁止 silent overwrite、same-name merge、path retarget。

### 4. 版本轴相互独立，不以数字相同自动等同

至少固定以下六个独立版本/修订轴：

1. ProductVersion；
2. ProjectDocument SchemaVersion；
3. ArtifactVersion；
4. RuntimePackageVersion；
5. EngineeringRevision；
6. JSON Schema dialect / validator version。

其中：

- ProductVersion 使用已冻结四段式 `major.minor.functional_revision.maintenance_revision`；
- ProjectDocument SchemaVersion 的 `MAJOR.MINOR.PATCH` 语义由 TD-03 WBS-05 唯一拥有；
- ArtifactVersion / RuntimePackageVersion 使用规范化 `MAJOR.MINOR.PATCH` 三段数值表示，但具体兼容语义由各 owning contract 定义；
- ProductVersion 不自动 bump、reset 或 derive SchemaVersion / ArtifactVersion / RuntimePackageVersion；
- EngineeringRevision 不等于 semantic version；JSON Schema dialect 也不等于 ProjectDocument SchemaVersion；
- Published/Effective `(logicalIdentity, concreteVersion)` 不得原地修改内容。

### 5. VersionRequirement 只允许 EXACT / RANGE，发布前必须锁定 exact version

统一 VersionRequirement：

```text
kind = EXACT | RANGE
```

- EXACT 只携带 exactVersion；
- RANGE 使用 minInclusive / maxExclusive 边界，至少一个 bound；
- `latest/current/newest`、caret、tilde、wildcard 和网络失败后的 silent fallback 均禁止；
- Draft 可保留显式 unresolved requirement；
- Effective / Release / RuntimePackage build 前，所有 REQUIRED requirement 必须 deterministic resolve 为 exact lock；
- 每个 product/tool release 必须声明显式 readable schema support rules，并且 exactly one `canonicalWriteSchemaVersion`。

### 6. 迁移采用显式、版本化、不可原地改写的 Plan / Execution / Result

迁移固定分四类：

- `SCHEMA`
- `ASSET`
- `INSTANCE`
- `RUNTIME_INSTANCE`

每次迁移必须有明确 kind、owner、exact source、exact target、plan version、result 与 evidence。

- `MigrationPlan` 是版本化、不可原地改写的迁移意图；`implementationRef` 只指向实现，不冻结脚本 DSL；
- `MigrationExecution` 是独立事实，source baseline immutable，target candidate 在隔离 workspace/staging 中形成；
- IdentityMap 复用统一引用语义，不另造 ID 规则；
- execution outcome 仅 `COMPLETED / FAILED / CANCELLED / OUTCOME_UNKNOWN`；
- `OUTCOME_UNKNOWN` 必须先 reconcile，禁止盲目重试制造第二 target revision/version；
- SCHEMA / INSTANCE 成功迁移到 ProjectDocument 时，通过 TD-03 WBS-04 atomic save exactly commit 1 个新 engineering revision；FAILED/CANCELLED 不改变 committed head；历史 revision 不原地重写；
- RUNTIME_INSTANCE migration 不编辑 ProjectDocument，默认采用 new RuntimePackage acceptance + controlled switchover，历史运行事实不可改写。

### 7. 兼容性采用方向化、场景化、默认拒绝的四级框架

公共 compatibility outcome exactly four：

1. `COMPATIBLE`
2. `MIGRATION_REQUIRED`
3. `BREAKING`
4. `UNSUPPORTED`

`UNRESOLVED` 是 assessment state，不是第五个 outcome；规则或证据不足时必须 fail-closed，outcome absent。

每次 assessment 必须带：

- exact source evidence；
- exact target/consumer evidence；
- direction：source → target/consumer；
- context：`READ_INSPECT / EDIT_SAVE / EFFECTIVE_RELEASE / RUNTIME_ACCEPT`；
- rule identity/version；
- outcome/state 与 evidence。

规则解析优先级：owning contract explicit rule → product/tool support policy → explicit compatibility registry rule → 无规则则 UNRESOLVED。禁止 same-major shortcut、version-only shortcut、parseable shortcut 和 silent downgrade。

只读检查不授予 write/release/runtime activation 权限。`MIGRATION_REQUIRED` 必须先走显式 MigrationPlan；迁移成功后形成新的 target baseline，并重新做 fresh assessment，禁止原地把旧 assessment 改成 COMPATIBLE。人工确认也不得把 BREAKING / UNSUPPORTED / UNRESOLVED 直接重标为 COMPATIBLE。

### 8. ProjectDocument schema-specific Authority 继续归 TD-03

本 ADR 不建立第二套 ProjectDocument Schema 兼容规则：

- TD-03 WBS-05 唯一拥有 ProjectDocument SchemaVersion 的 MAJOR/MINOR/PATCH 语义、unknown-core/extensions policy 与 schema-specific 7-step assessment；
- TD-04 generic compatibility layer只消费其 outcome/evidence，不重算；
- TD-03 WBS-04 唯一拥有 ProjectDocument committed revision 的 logical atomicity；Schema migration 成功必须通过其 atomic save 产生一个新 committed revision；
- 当前 pre-freeze Existing machine schema 不因本 ADR 生效而自动成为 canonical `1.0.0`；首次统一 machine landing 仍需独立实现与验证。

## 后果

### 正向后果

- Designer、Runtime、工程、模型、资产和发布不再各自定义稳定 ID；
- copy/fork/import、迁移和兼容行为具备确定的身份与版本证据；
- 发布与运行结果可由 exact source revision、schema、dependency lock、RuntimePackage version/digest 重现；
- 不支持、未知和缺规则状态统一 fail-closed，减少静默数据损坏；
- 迁移与兼容历史形成 append-only evidence，可支持审计和问题追踪；
- TD-03 与 TD-04 权限边界清晰，不形成并列 Schema Authority。

### 成本与约束

- Existing 自由字符串 ID、自由版本字段和旧工程格式需要受控 classifier/conversion/migration；
- Schema、C++ model、parser/serializer、资产与 RuntimePackage contract 后续必须统一落地这些规则；
- 显式 version lock、MigrationPlan、CompatibilityAssessment 会增加实现对象和审计数据，但这是可复现、可恢复的必要成本；
- 旧代码中依赖 name/path、implicit latest、silent fallback 或 permissive parsing 的路径必须移除或降级为受控 legacy handling。

## 实施与传播

本 ADR 生效后：

- TD-03 first unified machine landing 必须使用本 ADR 的 CanonicalId / IdentityRef / VersionRequirement，并继续服从 TD-03 自身 schema-specific contract；
- TD-05 Designer 必须把 TemporaryEditRef 限定在编辑实现内部，在 save/commit 前归一到稳定 IdentityRef 或显式 unresolved；
- TD-06 Runtime 只消费已发布 RuntimePackage 与 exact evidence，不以 ProjectDocument 或隐式 latest 补兼容信息；
- TD-07~TD-13 的模型、逻辑、数据、Adapter、存储、发布与运行包设计必须复用统一身份/版本/迁移/兼容框架；
- TD-16/TD-18 的验证只需证明这些关键不变量，不得另造平行身份/版本/兼容语义；
- 具体 machine landing、legacy conversion、migration code 与运行时实现继续由后续实现任务承担，本 ADR 不直接修改 Schema/C++。

## 生效条件

本 ADR 仅在以下条件全部满足后可标记 `effective`：

1. 项目负责人明确批准本决策；
2. ADR-HY-015 注册表从 `reserved/in-review` 更新为 `active/effective`；
3. `approved_on/effective_on` 与本 ADR metadata / DOC-CONTROL 一致；
4. ADR 索引进入“已生效架构决策”；
5. TD-04 WBS-01~05 正式成果仍作为字段级/接口级详细设计来源，不被本 ADR 反向改写。

## 约束与限制

- 不建立第二套 ProjectDocument Schema Authority，也不以 ProductVersion、ArtifactVersion 或 RuntimePackageVersion 反向推导 SchemaVersion。
- 不允许 `latest/current`、same-major、parseable 或 silent fallback 作为兼容捷径；缺少规则或证据时保持显式未解析/不支持状态。
- 迁移不得原地改写已提交历史事实；结果未知必须先 reconcile，不能盲目重试生成第二 target。
- 本 ADR 只冻结架构语义与责任边界，不规定数据库、消息系统、脚本 DSL、类级接口或具体字段布局；这些由 owning detailed design / machine contract 承担。

## 相关文档与追踪

- `TD04-WBS01-02-统一标识与引用规范.md`（#2192 / PR #2194）
- `TD04-WBS03-05-版本迁移与兼容机制.md`（#2195 / PR #2196）
- `TD03-WBS04-保存事务与异常恢复数据契约.md`
- `TD03-WBS05-Schema版本与兼容机制.md`
- ADR-HY-008《ProjectDocument 持久化契约与旧工程格式》
- ADR-HY-009《模型体系总体设计基线》
- Parent TD #1315

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 0.1 | 2026-08-20 | 基于 TD-04 WBS-01~05 已冻结设计形成 ADR；补齐 Parent #1315 明列的稳定引用/临时编辑引用架构分层，不改变已冻结 CanonicalId/Version/Migration/Compatibility 语义 | 架构负责人 | 项目负责人 |