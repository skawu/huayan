---
doc_id: TD03-WBS02-ENGINEERING-CONTENT-DOMAINS-RETIRED-2176
title: TD-03 WBS-02 工程子域组织结构（已退役，被 #2192 取代）
locale: zh-CN
document_type: design-deliverable
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: retired
lifecycle: 已退役
implementation_scope: version-bound
document_revision: "0.1"
product_baseline: V0.0.0.0
product_stage: V0.0
owner: architecture-owner
author: 架构负责人
reviewers:
  - project-owner
approver:
approved_on:
effective_on:
last_reviewed: 2026-08-15
review_due: 2027-02-15
classification: internal
retention_class: product-lifecycle
source_doc_id: TD03-WBS01-PROJECTDOCUMENT-TOP-SCHEMA
source_commit: null
supersedes: []
superseded_by: TD03-WBS02-ENGINEERING-CONTENT-DOMAINS
retirement_reason: "基于已 superseded 的 Authority #1342 comment 5302010335；由 Issue #2192 / PR 当前 AT 的正式 WBS-02 文档（基于 #1346/#1348）取代"
trace_links: ["#1314", "#1342", "#2175", "#2192", "ADR-HY-008", "ADR-HY-009", "TD03-WBS01-PROJECTDOCUMENT-TOP-SCHEMA", "Huayan模型体系设计#0.13"]
generated_from: TD03-WBS01-PROJECTDOCUMENT-TOP-SCHEMA
---

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| TD03-WBS02-ENGINEERING-CONTENT-DOMAINS | 0.1 | 评审中 | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 |  | — | 2026-08-15 |
<!-- DOC-CONTROL:END -->

# TD-03 WBS-02 工程子域组织结构

## 目的

把 `TD-03 WBS-02` Design Authority（`#1342` comment `5302010335`）已冻结的 **EngineeringContent 12-domain 工程子域组织结构** 落成唯一正式架构设计文档。本 AT 只编码已批准设计、只读核对 Authority / Existing machine facts；不修改 canonical JSON Schema、C++、CMake、tests、workflow、.agents、HY-OD、ADR、模型体系正文或 WBS-01 已合并文档。

## 适用范围

- 适用对象：ProjectDocument 作为工程聚合根下，REQUIRED `content` 的唯一一级工程子域组织与事实所有权。
- 适用环节：`content` 一级子域划分、各域职责边界、跨域引用与唯一归属不变量。
- 不适用：root `schemaVersion/metadata/revision/references/validation/extensions` 职责（WBS-01）、Stable ID/URI/Reference 编码（WBS-03）、revision/save/recovery（WBS-04）、兼容/迁移算法（WBS-05）、测试 fixture（WBS-06）、机器 Schema/C++ 落地。

## 目标读者

- 工程模型设计者与维护者
- Designer / Runtime 开发者
- 文档治理与配置管理角色
- 需要理解 `content` 子域边界与事实所有权的评审与审计人员

## 约束与限制

- 本文**只读承载**以下上位 Authority，不得改写、重定义或覆盖其语义：
  - `ADR-HY-008-ProjectDocument持久化契约`（已生效，1.1；唯一目标机器事实源）
  - `ADR-HY-009-模型体系总体设计基线`（已生效，1.4；冻结模型语义）
  - 《Huayan 模型体系设计》#0.13 第 14～17 章（工业应用 / 工程聚合 / 资产与复用 / 发布与运行投影）
  - `HY-OD-002 V2.1`（ProjectDocument 是工程持久化唯一逻辑根；Designer 编辑工程修订；生产 Runtime 消费已接纳 RuntimePackage）
  - `TD03-WBS01-PROJECTDOCUMENT-TOP-SCHEMA`（已生效 WBS-01 顶层契约）
  - `TD-03 WBS-02 Design Candidate`（#1342 comment `5302010335`）
- 本文不引入与 ADR-HY-009 冻结模型语义相冲突的内容；Schema/代码不得反向新增模型语义。
- 本文为 `评审中（in-review）` 状态的设计规范，冻结的是 WBS-02 `content` 子域组织；WBS-03~05 的内部契约不在本范围。

## 1. 上位不变量

WBS-01 已冻结：ProjectDocument 根只有 7 个 canonical envelope；工程业务内容只能进入 REQUIRED `content`。WBS-02 不得新增 root sibling，不得修改 `schemaVersion/metadata/revision/references/validation/extensions` 的既有职责。

`content` 是 Engineering Aggregate Content 唯一入口。本 WBS 只定义 `content` 的一级工程子域组织和事实所有权；具体稳定 Reference 表达归 WBS-03，revision/save/recovery 归 WBS-04，兼容/迁移算法归 WBS-05，测试 fixture 归 WBS-06。

## 2. `EngineeringContent` canonical 一级子域：exactly 12

```text
EngineeringContent
├── settings?       : EngineeringSettingsDomain
├── definitions?    : LocalDefinitionsDomain
├── objects?        : ObjectInstanceDomain
├── applications?   : ApplicationInstanceDomain
├── presentation?   : PresentationDomain
├── data?           : DataConnectionDomain
├── behavior?       : BehaviorDomain
├── monitoring?     : MonitoringDomain
├── semantics?      : SemanticMappingDomain
├── resources?      : EngineeringResourceDomain
├── releaseConfig?  : ReleaseConfigurationDomain
└── provenance?     : EngineeringProvenanceDomain
```

`content` 本身由 WBS-01 REQUIRED；上述 12 个子域在持久化结构层均 OPTIONAL，以允许 Draft 工程部分完成。是否满足 Effective/Release 完整性由 validation/gate 判定，不通过“所有 domain 必须存在”伪造有效性。

目标 `content` 为 closed core：一级不得出现以上 12 个之外的 canonical domain。未知/第三方扩展仍走 WBS-01 根 `extensions`，不得在 `content` 下再发明通用扩展桶。

## 3. 12 个子域的唯一事实所有权

1. **settings**：工程级、环境无关的工程设置。不得保存 Project identity/schemaVersion/revision/workspace/runtime/release fact。
2. **definitions**：本工程正式拥有的本地定义（例如经授权创建的工程本地对象/应用等定义）。外部/资产化定义只通过根 `references` 锁定，不得复制进本域形成第二事实源。
3. **objects**：对象实例、实例配置、正式 Part/Relation 结构与工程对象拓扑。对象类型定义不归本域。
4. **applications**：工业应用实例、应用角色分配、应用实例级配置与 application-role binding。工业应用定义不与实例混写。
5. **presentation**：页面、导航、组件实例、表现绑定与工程期交互配置。组件定义属于 `definitions` 或根外部 `references`；Designer workspace/selection/zoom/layout sidecar 不进入本域。
6. **data**：数据源声明、外部端点、Data Connection、Adapter/协议映射及数据语义绑定。协议地址不得成为对象身份；application-role binding 不归 data。
7. **behavior**：工程级 Trigger / Condition / Rule / Action / Action Plan 配置。Rule Evaluation、Action Execution、Command Runtime Result 等运行事实禁止进入。
8. **monitoring**：Alarm/Trend/History/Diagnostic 的设计定义与工程配置。Alarm Instance、采样历史、当前诊断等运行事实禁止进入。
9. **semantics**：本工程的本体/语义映射选择与工程语义映射配置。Ontology/知识定义及其具体版本锁归外部定义/根 `references`；候选推断结果不得成为工程正式事实。
10. **resources**：工程自有资源的逻辑清单/描述与工程归属。资源 locator、URI、内嵌/外置、大资源校验与 package 组织由 WBS-03；外部 Asset/Package 版本依赖归根 `references`。
11. **releaseConfig**：仅环境无关的发布意图/发布配置。Release Candidate、Release Baseline、RuntimeSnapshot、RuntimePackage、Deployment/Admission/Activation 状态均不属于本域。
12. **provenance**：工程内容的来源、导入来源、复制来源及迁移来源追踪入口。不得承载 revision journal/atomic-save 事实，也不得承载 Migration Execution 全历史；具体兼容/迁移语义由 WBS-05。

## 4. 必须冻结的去耦规则

- **Binding 不是独立 domain**：application-role binding → `applications`；presentation binding → `presentation`；data/adapter binding → `data`；semantic mapping → `semantics`。禁止恢复通用 `bindings[]` 根/子域桶。
- **Topology 不是独立 domain**：对象 Part/Relation/组合拓扑 → `objects`；页面导航 → `presentation`；Data Connection graph → `data`。目录树/资源树不能代替任何语义拓扑。
- **Component 不是独立 domain**：component instance → `presentation`；component definition → `definitions` 或外部 `references`。
- **Asset 不是 content domain**：外部 Asset/Package 依赖及版本锁 → root `references`；本工程自己的资源清单 → `resources`。
- **Validation 不是 content domain**：当前工程修订验证摘要仍在 root `validation`。
- **Revision 不是 content domain**：当前 revision envelope 仍在 root `revision`。

## 5. 唯一归属不变量

每一个持久化的工程语义实体必须只有一个 Primary Owning Domain。跨域只能建立语义引用，不得复制目标实体形成 shadow copy。

- stable identity 不得由名称、目录、数组位置、页面位置、协议地址决定；
- 同一实体 ID 不得在两个 content domain 各定义一次；
- consumer 可以缓存派生投影，但缓存不进入 canonical ProjectDocument；
- domain 缺失表示 Draft 中该域尚未形成，不等同于运行时 unavailable；
- 有效工程的必需项是否完整由验证规则决定，不由 domain presence 单独判断。

## 6. 子域关系（语义级，不定义 Reference 编码）

- `objects` 消费本地/外部 definitions；
- `applications` 消费 definitions + objects；
- `presentation` 消费 applications/objects/definitions/resources；
- `data` 消费 objects/applications/definitions，并提供受控工程数据连接；
- `behavior` 消费 applications/objects/data；
- `monitoring` 消费 applications/objects/data/behavior；
- `semantics` 映射 definitions/objects/applications 与外部语义上下文；
- `releaseConfig` 只引用已形成的工程内容与根 references，不复制各域内容；
- `provenance` 可追踪任一工程域来源，但不取得被追踪事实的所有权。

具体 Local ID / Stable ID / URI / Reference 结构、跨资源解析、required/optional reference 均由 WBS-03 冻结，本 WBS 只冻结“谁拥有事实、谁只能引用”。

## 7. Current → Target 机器事实映射

当前 `schemas/project-document.schema.json` / `ProjectModel.h` 仍是 Existing：

| # | Current（既有机器事实） | Target（WBS-02 目标） |
|---|---|---|
| M1 | `model.objects` | `content.objects` |
| M2 | `model.tagBindings` | `content.data`（按实际语义拆解，不保留通用 binding bucket） |
| M3 | `model.pages` | `content.presentation` |
| M4 | `model.actions` + `model.rules` | `content.behavior` |
| M5 | `model.alarms` + `model.trendConfigs` | `content.monitoring` |
| M6 | `model.adapterMappings` | `content.data` |
| M7 | root `assetReferences` | root `references`（不是 `content.resources`） |
| M8 | root `deploymentProfileRef`（按语义拆分） | 外部 profile identity/version lock → root `references`；环境无关发布意图 → `content.releaseConfig` |

Legacy `schemas/project.schema.json` 仅兼容输入：`pages/theme/designResolution/entryPageId` 归 `presentation`；`tags/dataSources` 归 `data`；`alarmRules/trendConfig` 归 `monitoring`。不得让 legacy root shape 反向成为 WBS-02 Authority。

## 8. Existing Gap Ledger

| Gap | Current（既有机器事实） | Target / Handoff |
|---|---|---|
| G1 | current `model` 只有 8 个泛数组，无正式工程子域边界 | target `content` 12 个 canonical domain 边界 |
| G2 | definitions/applications/settings/semantics/resources/releaseConfig/provenance 等 target domain 当前缺失 | 由 WBS-02 目标 `content` 引入 |
| G3 | `tagBindings` 使用通用 binding 概念，混淆 data mapping 与其它 binding | data/adapter binding → `content.data`，不保留通用 binding bucket |
| G4 | pages/actions/rules/alarms/trends/adapterMappings 以功能数组混装，无法表达唯一域所有权 | 按 M3~M6 映射至 presentation/behavior/monitoring/data |
| G5 | 当前对象 `parentId` 把结构压成父子树，不能覆盖正式 Part/Relation 语义 | 对象 Part/Relation 拓扑归 `content.objects`（WBS-02 不定义 item schema） |
| G6 | root `assetReferences/deploymentProfileRef` 与 WBS-01 target `references/content` 职责尚未 machine landing | 由 M7/M8 映射，后续 WBS-03/05 machine landing |
| G7 | `src/domain/.../ProjectDocument.h` 与 `src/model/project-model/HyProjectDocument.h` 存在不同 Existing shape | 均不得反向定义 target；代码向 WBS-02 目标收敛 |
| G8 | legacy project schema 的 root pages/tags/theme/alarmRules/trendConfig/dataSources 是 compatibility shape | 非 target；仅兼容输入，不反向成为 Authority |
| G9 | 当前没有机械检查能证明“每个工程实体只有一个 owning domain” | 唯一归属不变量（第 5 节）由下位校验/工具落实，本 WBS 只冻结规则 |

不得把 Gap 反向写成 Target 许可。

## 9. Explicit non-scope

本 WBS 不定义：
- 各 domain 内 item 的完整字段级 JSON schema；
- Stable ID/Local ID/URI/Reference 编码及 resolver；
- resource 嵌入/外置/package manifest 细节；
- revision/save/journal/atomic recovery；
- schema compatibility/migration algorithm；
- RuntimeSnapshot/RuntimePackage 内部结构；
- 机器 Schema/C++ 实际改造。

## 10. 无实例红线（No-Instance Red Line）

继承 ADR-HY-008：
- 正式文档禁止完整或局部 ProjectDocument JSON/YAML 实例；
- 禁止具体项目、页面、对象、点位、绑定、动作、告警、趋势、Adapter 映射值；
- 禁止复制 tests fixture；
- 规范性伪 IDL、字段/域名、约束常量不视为具体实例。

## 11. Mechanical Acceptance（机器可验收）

- canonical content domain slots = 12；
- content domain optional slots = 12；
- generic `model` target bucket = 0；
- generic `bindings` target bucket = 0；
- separate `topology` target bucket = 0；
- separate `component` target bucket = 0；
- WBS-02 introduced ProjectDocument root siblings = 0；
- each persisted engineering entity primary owning domain = exactly 1；
- external asset/package/version locks in content = 0；
- workspace state in content = 0；
- Runtime Fact/History in content = 0；
- Release Candidate/Baseline/RuntimeSnapshot/RuntimePackage in `releaseConfig` = 0；
- Current→Target mapping rows = 8 canonical existing mappings + legacy compatibility mapping group；
- Existing Gap Ledger >= 9；
- concrete ProjectDocument JSON/YAML instance in formal doc = 0；
- frozen model semantic mutation = 0；
- machine schema/code mutation = 0。

## 相关文档与追踪

- 上位 Authority：
  - `docs/zh-CN/04-系统架构/ADR/ADR-HY-008-ProjectDocument持久化契约.md`
  - `docs/zh-CN/04-系统架构/ADR/ADR-HY-009-模型体系总体设计基线.md`
  - `docs/zh-CN/04-系统架构/Huayan模型体系设计.md#0.13`（第 14～17 章）
  - `HY-OD-002 V2.1`
  - `docs/zh-CN/04-系统架构/TD03-WBS01-ProjectDocument顶层Schema.md`
  - `TD-03 WBS-02 Design Candidate`（#1342 comment `5302010335`）
- Parent：`#1342`（TD-03 WBS-02 候选）/ `#1314`（TD-03 总体）
- 关联既有：`docs/zh-CN/04-系统架构/TD02-WBS05-架构依赖红线与自动检查方案.md`（同类架构文档范式）
- 既有机器事实（只读）：`schemas/project-document.schema.json`、`schemas/project.schema.json`、`src/domain/include/huayan/domain/engineering/ProjectDocument.h`、`src/domain/include/huayan/domain/engineering/ProjectModel.h`、`src/model/project-model/HyProjectDocument.h`

## 修订记录

| 版本 | 日期 | 修订人 | 说明 |
| --- | --- | --- | --- |
| 0.1 | 2026-08-15 | 架构负责人 | 初稿，按 #1342 comment 5302010335 冻结 EngineeringContent 12-domain 子域组织、唯一归属不变量与 Current→Target 映射 |
