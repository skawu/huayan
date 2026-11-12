---
doc_id: TD03-WBS01-PROJECTDOCUMENT-TOP-SCHEMA
title: TD-03 WBS-01 工程模型 ProjectDocument 顶层 Schema
locale: zh-CN
document_type: design-deliverable
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: in-review
lifecycle: 评审中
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
source_doc_id: null
source_commit: null
supersedes: []
trace_links: ["#1314", "#1341", "#2168", "ADR-HY-008", "ADR-HY-009", "Huayan模型体系设计#0.13", "TD02-WBS05-ARCHITECTURE-BOUNDARY-GATES"]
generated_from: null
---

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| TD03-WBS01-PROJECTDOCUMENT-TOP-SCHEMA | 0.1 | 评审中 | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 |  | — | 2026-08-15 |
<!-- DOC-CONTROL:END -->

# TD-03 WBS-01 工程模型 ProjectDocument 顶层 Schema

## 目的

把 `TD-03 WBS-01` Design Authority（`#1341` comment `5301833680`）已冻结的 **ProjectDocument 顶层 Schema / IDL** 设计候选落成正式架构设计文档。本 AT 只编码已批准设计并对当前 Authority / 既有机器事实做只读复核；不修改 canonical JSON Schema、C++ `ProjectDocument`、CMake、测试、workflow 或产品实现。

## 适用范围

- 适用对象：ProjectDocument 工程持久化唯一逻辑根的**顶层（root）契约**。
- 适用环节：ProjectDocument 作为工程聚合根的结构、字段、类型与根级约束。
- 不适用：根以下子域内部结构（`content`/`references`/`revision` 内部 schema）、save/recovery 事务、schema 兼容/迁移算法、机器 Schema 落地、具体工程实例。这些由 TD-03 WBS-02~06 各自冻结。

## 目标读者

- 工程模型设计者与维护者
- Designer / Runtime 开发者
- 文档治理与配置管理角色
- 需要理解 ProjectDocument 顶层契约语义的评审与审计人员

## 约束与限制

- 本文**只读承载**以下上位 Authority，不得改写、重定义或覆盖其语义：
  - `ADR-HY-008-ProjectDocument持久化契约`（已生效，1.1）
  - `ADR-HY-009-模型体系总体设计基线`（已生效，1.4，冻结模型语义）
  - `Huayan模型体系设计.md#0.13`（模型体系总体设计）
  - `TD-03 WBS-01 Design Candidate`（#1341 comment `5301833680`）
- 本文不引入与 ADR-HY-009 冻结模型语义相冲突的内容；Schema/代码不得反向新增模型语义。
- 本文为 `评审中（in-review）` 状态的设计规范，冻结的是 WBS-01 顶层契约；WBS-02~05 的内部契约不在本范围。

## 1. Authority / Evidence 分类

**Authority**（具有反向约束力）
- HY-OD-002 V2.1：ProjectDocument 是工程持久化唯一逻辑根；Designer 编辑工程修订；生产 Runtime 不直接修改/消费 ProjectDocument，而消费已接纳 RuntimePackage。
- 《Huayan 模型体系设计》#0.13：工程聚合对象实例、工业应用实例、工程设置、页面/导航、数据连接、行为与监测、语义/资产引用、环境无关发布配置、校验摘要、来源/迁移；定义/工程/发布/运行事实分离。
- ADR-HY-008 1.1：`schemas/project-document.schema.json` 是唯一目标机器事实源，但当前仅为已验证基线，尚未完全冻结；必须补 `schemaVersion`、`additionalProperties` 策略等。
- ADR-HY-009 1.4：模型 0.13 是模型语义统一人类事实源；Schema/代码不得反向新增模型语义。

**Historical / Planning Input**（无反向 Authority）
- #944：一个目标 ProjectDocument + 旧格式单向迁移；正式文档/Schema 禁止具体工程实例。
- #1314：TD-03 总体范围与 WBS-01~06 划分。

**Existing Implementation / Machine Evidence**（不具有反向 Authority）
- `schemas/project-document.schema.json`：draft-04，current `required=[metadata, model]`，无 required `schemaVersion`，root 未定义 `additionalProperties`；`model` 多个泛 array。
- `schemas/project.schema.json`：legacy-runtime-project-v0 compatibility；虽含 `schemaVersion`，不得成为新目标根契约。
- `src/model/project-model/hy_project_document.h`：flat `projectId/name/schemaVersion/pages/tags/bindings`，与 canonical schema 当前形状不一致，属 Existing transition evidence。

结论：现有 JSON Schema 与 C++ 形状均不得反向冻结 WBS-01；本 WBS 根据 Authority 定义目标顶层契约，后续机器落地必须向其收敛。

## 2. 顶层契约（Top-level Contract）

ProjectDocument 根只允许以下 **7 个 canonical envelope**：

1. `schemaVersion` — REQUIRED
2. `metadata` — REQUIRED
3. `revision` — REQUIRED
4. `content` — REQUIRED
5. `references` — OPTIONAL
6. `validation` — OPTIONAL
7. `extensions` — OPTIONAL

根对象必须 `additionalProperties = false`。

规范性伪 IDL（仅描述类型与字段，非 ProjectDocument 实例）：

```text
ProjectDocument
├── schemaVersion : SchemaVersion
├── metadata      : ProjectMetadata
├── revision      : RevisionEnvelope
├── content       : EngineeringContent
├── references?   : ReferenceEnvelope
├── validation?   : ValidationSummary
└── extensions?   : ExtensionEnvelope
```

## 3. `schemaVersion`

- 必须位于根，REQUIRED。
- 表示 **ProjectDocument persistence schema version**，不得等同产品版本、工程修订、应用版本、资产版本或 RuntimePackage 版本。
- 表示形式冻结为规范化三段数字字符串：`MAJOR.MINOR.PATCH`。
- 本 WBS 只冻结表示与独立身份；MAJOR/MINOR/PATCH 兼容含义、升级/降级规则、支持区间由 TD-03 WBS-05 冻结。
- 当前 legacy `project.schema.json` 的自由字符串 `schemaVersion` 不能反向定义 canonical 兼容语义。

## 4. `metadata`

`metadata` 只拥有工程本体身份与人类可读描述，不拥有工作区状态、运行事实、发布事实或修订历史。

WBS-01 冻结的最小 canonical ownership：

- `id` — REQUIRED，稳定 Project Identity；工程复制必须生成新 ID。
- `name` — REQUIRED，人类可读名称，不是身份。
- `description` — OPTIONAL。
- `industry` — OPTIONAL，分类/描述，不是模型类型身份。
- `scenario` — OPTIONAL，分类/描述，不是应用/模型身份。

当前 `metadata.createdAt/updatedAt/createdBy/updatedBy/status/version` 不在本 WBS 继续确认为 metadata canonical owner：
- 修订时间/主体归 `revision`；
- 工程生命周期/校验状态由下位工程契约冻结；
- schema version 已由根 `schemaVersion` 独立表达；
- 产品/应用/资产版本不得塞入工程 metadata 形成多义 `version`。

这些 Existing 字段的保留/迁移由 WBS-04/05 与迁移设计处理，本 WBS 不直接删字段。

## 5. `revision`

`revision` 是“当前 ProjectDocument 属于哪个工程修订”的顶层 envelope。

WBS-01 只冻结职责：
- current revision identity/sequence 的唯一入口；
- parent/source revision trace 的唯一入口；
- revision actor/time/change provenance 的归属入口；
- 不承载 Release Candidate / Release Baseline 状态。

具体 revision ID、sequence 起点、parent 表达、journal/atomic save/recovery metadata 由 TD-03 WBS-04 冻结。

现有根级 `revisions` + `revisionNumber` 视为 Existing shape，不再作为目标顶层 sibling 继续扩张；后续统一映射到 `revision` envelope。

## 6. `content`

`content` 是 **Engineering Aggregate Content 的唯一顶层入口**。

根层禁止继续新增 `pages`、`tags`、`bindings`、`actions`、`alarms`、`modelDefinitions` 等平行业务 sibling。

`content` 必须能够承载模型 0.13 第 15.2 节规定的全部工程内容：工程设置、对象实例、工业应用实例与角色绑定、页面和导航、数据源与数据连接、行为和监测配置、本体/语义映射、环境无关发布配置、来源/迁移相关工程内容。

**但 WBS-01 不定义这些子域的 JSON 内部结构或具体 property 名称。** `content` 内的子域组织由 TD-03 WBS-02 唯一冻结，避免 WBS-01 越界形成第二份子域 Authority。当前根 `model` 只作为 Existing aggregation container；是否拆分/映射到 WBS-02 的正式 domain slots 由 WBS-02 决定。

## 7. `references`

`references` 是 ProjectDocument 对工程外版本化依赖的唯一顶层入口，至少需要覆盖目标能力：
- asset / package references；
- model/definition version locks；
- ontology / semantic-context version locks；
- other external resource references。

本 WBS 只冻结 envelope 的存在与所有权；稳定 ID、URI/Reference、跨资源解析、必需/可选引用规则由 TD-03 WBS-03 冻结。现有 `assetReferences`、`deploymentProfileRef` 属 Existing shape，后续不得继续各自在根扩张；应由 WBS-02/03 判断映射到 `content` 或 `references` 的正式位置。

## 8. `validation`

`validation` 只保存**工程修订的验证摘要/状态投影**，不得复制完整 Validation Run 历史事实或把运行事实写入工程。

具体字段、错误集合持久化策略、增量/全量验证边界由下位 Designer/validation 设计冻结。本 WBS 只保留稳定顶层入口。

## 9. `extensions` 与 unknown field policy

采用：**closed core + explicit extension surface + fail-closed future core**。

规则：
1. 根、`metadata` 等 WBS-01 core envelope 默认 `additionalProperties=false`。
2. 非标准扩展只允许进入根 `extensions`。
3. `extensions` key 必须使用受控 namespace（建议 reverse-DNS / URI-like stable namespace）；扩展不得覆盖 canonical 字段语义。
4. 扩展值可由所属 extension schema 校验；无 schema 的 extension 只能作为 opaque preserved payload，不能进入有效发布语义。
5. 未知 canonical core 字段不得被当前 writer 静默删除或忽略后再保存。
6. reader 遇到高于自身支持范围的 `schemaVersion` 时，不得以旧 schema 可写方式打开并覆盖；必须 fail-closed，或只允许 raw-preserving/read-only inspection。
7. 需要让旧 writer round-trip 的前向新增内容，必须使用 `extensions`，或经过 WBS-05 明确兼容版本策略。

## 10. 不得混入 ProjectDocument 的事实（Explicit Exclusions）

正式文档显式列出以下**不属于** ProjectDocument 根状态：
- Designer workspace/window/layout/undo/selection/zoom = 0（使用 sidecar）；
- Runtime current facts / history = 0；
- Release Candidate / Release Baseline / RuntimeSnapshot / RuntimePackage 不是 ProjectDocument root state；
- 模型定义通用语义不得复制进入工程实例成为第二事实源；
- production Runtime 不直接编辑或加载 ProjectDocument。

## 11. Existing Gap Ledger（Current / Target 分离）

| Gap | Current（既有机器事实） | Target / Handoff（WBS-01 目标） |
|---|---|---|
| G1 | canonical schema 无 required root `schemaVersion` | WBS-01 target requires root `schemaVersion`；machine landing downstream |
| G2 | root `additionalProperties` 未定义 | root closed core + explicit `extensions` |
| G3 | `metadata` 混入 `version/status/time/actor` 多义字段 | canonical ownership 分离；迁移交 WBS-04/05 |
| G4 | `model` 内多个 untyped array | WBS-02 收紧，不在 WBS-01 越界定义 item |
| G5 | `assetReferences/deploymentProfileRef/revisions/revisionNumber` 根级散列 | 映射到 `references/revision/content` envelopes |
| G6 | `hy_project_document.h` flat `projectId/pages/tags/bindings` 与 canonical schema 不一致 | Existing transition debt；代码不得反向定义目标 schema |
| G7 | current canonical schema = draft-04 | 允许继续作为当前 validator 基线；schema draft 升级由验证闭环后独立实施 |
| G8 | unknown-field preservation 未定义 | closed core + namespaced extensions + future-core fail-closed |
| G9 | legacy schema `schemaVersion` 自由字符串 | compatibility only；不参与 canonical version authority |

不得把 Gap 反向写成 Target 许可。

## 12. Mechanical Acceptance（机器可验收）

- root canonical envelopes = 7
- required root envelopes = 4（`schemaVersion`/`metadata`/`revision`/`content`）
- optional root envelopes = 3（`references`/`validation`/`extensions`）
- root `additionalProperties=false`
- stable project identity owner = `metadata.id`
- persistence schema version owner = root `schemaVersion`
- engineering content root aggregate entries = 1（`content`）
- external versioned reference root aggregate entries = 1（`references`）
- revision root aggregate entries = 1（`revision`）
- explicit extension root entry = 1（`extensions`）
- workspace state in ProjectDocument = 0
- Runtime Fact/History in ProjectDocument = 0
- Release Baseline/RuntimeSnapshot/RuntimePackage persisted as ProjectDocument root state = 0
- unknown canonical core silently accepted/written = false
- concrete ProjectDocument JSON/YAML instances in formal doc = 0
- frozen model semantic mutation = 0
- machine schema/code mutation = 0

## 13. Explicit Non-scope / Handoff

- WBS-02：`content` 子域组织；
- WBS-03：references / ID / URI / Reference；
- WBS-04：revision / save / atomic recovery；
- WBS-05：schema compatibility / version / migration；
- WBS-06：仅测试目录的完全虚构契约 fixture。

本 WBS 不修改 `schemas/project-document.schema.json`。机器 Schema 等待相关下位契约完成后统一落地，避免半完成 machine fact 提前形成新事实源。JSON Schema draft-04 → 2020-12 的实际升级不在本 AT；必须遵守 ADR-HY-008 的 validator/ref 闭环条件。

## 14. 无实例红线（No-Instance Red Line）

继承 ADR-HY-008：
- 正式文档禁止完整或局部 ProjectDocument JSON/YAML 实例；
- 禁止具体项目、页面、模型、点位、绑定、动作、告警、趋势、Adapter 映射值；
- 禁止复制 tests fixture；
- Schema `examples` 不在本 AT 修改范围。

## 相关文档与追踪

- 上位 Authority：
  - `docs/zh-CN/04-系统架构/ADR/ADR-HY-008-ProjectDocument持久化契约.md`
  - `docs/zh-CN/04-系统架构/ADR/ADR-HY-009-模型体系总体设计基线.md`
  - `docs/zh-CN/04-系统架构/Huayan模型体系设计.md#0.13`
  - `TD-03 WBS-01 Design Candidate`（#1341 comment `5301833680`）
- Parent：`#1341`（TD-03 总体）
- 关联既有：`docs/zh-CN/13-过程产物/TD02-WBS05-架构依赖红线与自动检查方案.md`（同类架构文档范式）
- 既有机器事实（只读）：`schemas/project-document.schema.json`、`schemas/project.schema.json`、`src/model/project-model/hy_project_document.h`

## 修订记录

| 版本 | 日期 | 修订人 | 说明 |
| --- | --- | --- | --- |
| 0.1 | 2026-08-15 | 架构负责人 | 初稿，按 #1341 comment 5301833680 冻结 ProjectDocument 顶层 7-envelope 契约；R6 对齐正式 WBS 文档 metadata/DOC-CONTROL 范式 |
