---
doc_id: TD03-WBS02-ENGINEERING-CONTENT-DOMAINS
title: TD-03 WBS-02 工程内容域组织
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
last_reviewed: 2026-08-20
review_due: 2027-02-20
classification: internal
retention_class: product-lifecycle
source_doc_id: TD03-WBS01-PROJECTDOCUMENT-TOP-SCHEMA
source_commit: null
supersedes: []
trace_links: ["#1314", "#1346", "#1347", "#1348", "#2192", "ADR-HY-008", "ADR-HY-009", "TD03-WBS01-PROJECTDOCUMENT-TOP-SCHEMA", "TD03-WBS03-REFERENCE-RESOURCE-ORGANIZATION", "TD03-WBS05-SCHEMA-VERSION-COMPATIBILITY", "TD03-WBS06-CONTRACT-FIXTURES", "Huayan模型体系设计#0.11", "Huayan模型体系设计#0.13", "HY-OD-002"]
generated_from: TD03-WBS01-PROJECTDOCUMENT-TOP-SCHEMA
---

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| TD03-WBS02-ENGINEERING-CONTENT-DOMAINS | 0.1 | 评审中 | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 |  | — | 2026-08-20 |
<!-- DOC-CONTROL:END -->

# TD-03 WBS-02 工程内容域组织

## 目的

把 `TD-03 WBS-02` Coordinator Design Candidate（`#1348` comment `5355615292`，Design Authority PASS）已冻结的 **工程内容域（content）组织** 落成唯一正式架构设计文档。本 AT 只编码已批准设计、只读核对 Authority / Existing machine facts；不修改 canonical JSON Schema、C++、CMake、tests、workflow、.agents、HY-OD、ADR、模型体系正文或 WBS-01/03/05/06 已合并文档。

## 适用范围

- 适用对象：ProjectDocument 根下 `content` 的 12 个**工程内容域**的语义分类、命名、边界、类别（核心/组织/投影/资源）、必选性（全部 OPTIONAL），以及它们与「跨域一致性目录」和「外部引用」的关系。
- 适用环节：`content` 子域的枚举与定义、跨域中心映射/关联目录的归属（不在本聚合内）、内部（同包）与外部（TD-04 引用）边界、与 TD-03/TD-04 接口分工的对齐、与现有机器事实的 reconcile。
- 不适用：root `schemaVersion/metadata/revision/references/validation/extensions` 职责（WBS-01，其中 `references` 外部依赖 owner 见 WBS-03）、`IdentityRef`/`VersionRequirement` 的**具体字节编码**（交 TD-04）、revision/save/recovery（WBS-04）、兼容/迁移算法（WBS-05）、测试 fixture（WBS-06）、机器 Schema/C++ 落地、package 文件格式细节。

## 目标读者

- 工程模型设计者与维护者
- Designer / Runtime 开发者
- 文档治理与配置管理角色
- 需要理解 content 子域边界与跨域目录归属的评审与审计人员

## 约束与限制

- 本文**只读承载**以下上位 Authority，不得改写、重定义或覆盖其语义：
  - `ADR-HY-008-ProjectDocument持久化契约`（已生效，1.1；唯一目标机器事实源）
  - `ADR-HY-009-模型体系总体设计基线`（已生效，1.4；冻结模型语义）
  - 《Huayan 模型体系设计》#0.11 第 10 章（工程内容域分类）、#0.13 第 12 章（数据与监控）、第 14～17 章（工程聚合/工业应用/发布与运行投影）
  - `HY-OD-002 V2.1`（ProjectDocument 是工程持久化唯一逻辑根；Designer 编辑工程修订；生产 Runtime 消费已接纳 RuntimePackage）
  - `TD03-WBS01-PROJECTDOCUMENT-TOP-SCHEMA`（已生效 WBS-01 顶层契约）
  - `TD-03 WBS-02 Coordinator Design Candidate`（#1348 comment `5355615292`）
  - TD-03/TD-04 接口分工 note（#1347 comment `5302413354`）
- 接口分工（#1347 comment `5302413354`）：本 WBS 冻结 12 个 content 域的语义/命名/类别/必选性/边界；具体的 `IdentityRef`/`VersionRequirement` 字节编码由 TD-04 冻结。本文不重新定义其编码。
- 本文不引入与 ADR-HY-009 冻结模型语义相冲突的内容；Schema/代码不得反向新增模型语义。
- 本文为 `评审中（in-review）` 状态的设计规范，冻结的是 `content` 12 域组织与跨域目录归属；TD-04 的 Identity/Version 具体编码不在本范围。
- 本文不修改、不覆盖 #1348 comment `5355615292` 已冻结设计；修复以 Authority 为准，不扩权修改 Authority。

## 1. 上位不变量与 content 12 域

WBS-01 已冻结：ProjectDocument 根只有 7 个 canonical envelope（`schemaVersion`/`metadata`/`revision`/`references`/`content`/`validation`/`extensions`）。`content` 承载 12 个工程内容域，本 WBS 将其显式枚举、命名并分类。WBS-02 不得新增 root sibling，不得修改其它 envelope 的既有职责。

### 1.1 12 个工程内容域枚举

下列 12 个域是 `content` 下被冻结的工程内容域；全部为 **OPTIONAL**，`metadata`/`revision` 二者必需。

| # | content 子域 | 职责（一句话） | 类别 |
|---|---|---|---|
| 1 | `settings` | 工程级配置与全局参数 | 核心 |
| 2 | `definitions` | 工程级可复用定义/类型（如测量类型、单位） | 核心 |
| 3 | `objects` | 设备/实体等工程对象实例 | 组织 |
| 4 | `applications` | 画面/应用等面向使用者的呈现装配 | 投影 |
| 5 | `presentation` | 主题/样式等呈现资源 | 投影 |
| 6 | `data` | 标签/数据点等运行期数据符号 | 组织 |
| 7 | `behavior` | 脚本/计算/规则等行为逻辑 | 组织 |
| 8 | `monitoring` | 告警/趋势等监控配置 | 组织 |
| 9 | `semantics` | 语义上下文/本体映射 | 投影 |
| 10 | `resources` | 工程自有资源逻辑清单（见 WBS-03 `content.resources`） | 资源 |
| 11 | `releaseConfig` | 发布与运行投影配置 | 投影 |
| 12 | `provenance` | 来源/作者/创建等溯源信息 | 核心 |

> 类别划分（核心 / 组织 / 投影 / 资源）仅为语义聚类，不改变必选性——12 域一律 OPTIONAL。

### 1.2 跨域一致性目录不在本聚合内

「跨域一致性中心目录 / 关联映射」（cross-domain consistency catalog，如 标签↔对象↔绑定 的全局映射表、命名唯一性校验索引）**不属于** ProjectDocument 聚合根内的 `content` 子域，也不属于 `references`（`references` 仅承载外部版本化依赖，见 WBS-03）。该目录是 Designer / Runtime 在加载或校验阶段由 12 域内容**派生/计算**的视图，其权威归属在产品模型体系设计（#0.11/#0.13）与具体的校验/索引实现，不在本 WBS 冻结范围内。

## 2. 机器现状对齐（Current→Target）

本节以只读方式核对 Existing machine facts，并标注 Target（本 WBS 冻结设计）与现状的差异。仅描述，不改写机器源；落地由 TD-16 统一编排。

### 2.1 `schemas/project-document.schema.json`（Current→Target）

| 维度 | Current（Existing） | Target（WBS-02 冻结） | 备注 |
|---|---|---|---|
| root required | `metadata`, `model` | `metadata`, `revision` 必需；`content`/`references`/`validation`/`extensions` OPTIONAL | 与 WBS-01 七信封对齐 |
| metadata 键 | `id`, `name` 必需；另含 `version`/`status`/`createdBy`/`createdAt`/`updatedBy`/`updatedAt`/`industry`/`scenario` | `id`, `name` 必需；其余可选 | 一致 |
| 内容根 | `model`（扁平 `objects` 数组） | `content`（12 域） | 现状为预冻结扁平结构；Target 为域化 |
| 引用根 | 无 | OPTIONAL `references`（外部依赖 owner，WBS-03） | 现状缺失 |
| instances | 禁止 examples/示例载荷 | 禁止 examples/示例载荷 | 一致（无实例红线） |

### 2.2 `src/domain/include/huayan/domain/engineering/EngineeringModels.h`（Current→Target）

| 维度 | Current（Existing） | Target（WBS-02 冻结） | 备注 |
|---|---|---|---|
| 工程模型类型 | 生产类型 `ModelPage`/`ModelAction`/`ModelRule`/`ModelAlarm`/`ModelObject`/`ModelTagBinding`/`ModelTrendConfig` 等 | 12 域的语义分类映射（如 `applications`↔`ModelPage`，`monitoring`↔`ModelAlarm`，`behavior`↔`ModelAction`/`ModelRule`） | 现状类型属生产层，Target 在持久化 content 域组织，二者投影关系由 TD-16 落地 |
| 跨域目录 | 无中心 catalog 类型 | 不在本聚合（见 §1.2） | 一致 |
| 校验 | `ModelValidationResult`/`ValidationItem` | 校验结果结构保持生产层；content 域校验规则由模型体系设计约束 | 一致 |

### 2.3 `src/model/project-model/HyProjectDocument.h`（Current→Target）

| 维度 | Current（Existing） | Target（WBS-02 冻结） | 备注 |
|---|---|---|---|
| 工程文档结构 | `projectId`/`name`/`schemaVersion` + 扁平 `pages`/`tags`/`bindings`（各含 `*Ref`） | `content` 12 域 + 同包内部引用（见 §3） | 现状 `*Ref`（如 `HyProjectPageRef`）为包内引用，非外部 TD-04 引用 |
| 外部引用 | 无 | 外部依赖统一在 `references`（WBS-03） | 一致 |

### 2.4 `src/domain/include/huayan/domain/project/Project.h`（Current→Target）

| 维度 | Current（Existing） | Target（WBS-02 冻结） | 备注 |
|---|---|---|---|
| ProjectDocument | `id`/`name`/`description`/`version`/`tagIds`（vector） | 与 WBS-01 `metadata.id`/`metadata.name` 对齐；无跨域 catalog | `tagIds` 仅为扁平示例，印证现状无跨域中心目录，与 §1.2 一致 |

## 3. 内部引用（同包）与外部引用（TD-04）边界

- **内部引用（同包/同 ProjectDocument）**：如 `HyProjectPageRef`、`HyProjectTagRef`、`HyProjectBindingRef`（均在 `src/model/project-model/HyProjectDocument.h` 同一包内），以及 `content` 12 域之间的关联（例如 `data` 域标签被 `monitoring` 域告警引用），属于**工程内部**对象引用，**不构成外部版本化依赖**，不在 `references` 内声明（WBS-03）。
- **外部引用（TD-04）**：跨包/跨工程/跨资产包的版本化依赖（如引用外部资产包、ontology），其 `IdentityRef`/`VersionRequirement` 具体字节编码由 **TD-04** 冻结，声明位置统一为根 OPTIONAL `references`（WBS-03 外部依赖 owner）。本 WBS 只冻结「12 域内容 + 内部同包引用不进入 `references`」的边界，不定义 TD-04 编码。
- 边界红线：任何 `content` 内部引用不得被误登记为 `references` 的外部依赖；`references` 不得承载工程自有内容（自有资源在 `content.resources`，见 WBS-03）。

## 4. 与 TD-03 / TD-04 接口分工对齐

- 本 WBS 负责：`content` 12 域的语义/命名/类别/必选性/边界，跨域目录归属声明（不在聚合内），内部同包引用与外部 TD-04 引用的边界。
- TD-04 负责：`IdentityRef`/`VersionRequirement` 的具体字节编码（含内部 `*Ref` 与外部 `references` 条目的统一或区分编码），由其冻结设计文档承载。
- 对齐保证：本 WBS 冻结的 12 域命名与必选性，为 TD-04 编码与 WBS-03 `references`、WBS-05 兼容/迁移、WBS-06 fixture 提供稳定语义底座；TD-04 编码上线不改变本 WBS 的域组织语义。

## 5. 与现有机器事实的 reconcile

- `project-document.schema.json` 的 `metadata`（`id`/`name`）与 WBS-01/WBS-02 Target 一致；根 `model`（扁平 `objects`）为预冻结结构，Target 升级为域化 `content` 12 域，由 TD-16 统一落地，本文不就地改写 Schema。
- `EngineeringModels.h` 生产类型与 12 域存在稳定的投影关系（如 `applications`↔`ModelPage`、`monitoring`↔`ModelAlarm`、`behavior`↔`ModelAction`/`ModelRule`），本文仅记录映射语义，不修改生产类型。
- 现有机器证据中**均无跨域中心 catalog 类型**，印证 §1.2「跨域一致性目录不在本聚合内」的判定；若未来需派生目录，其归属仍按产品模型体系设计，不在本 WBS 落地。
- 所有 machine facts 核对为只读；本文不发起 Schema/C++/CMake 变更。

## 6. 机械验收（Mechanical Acceptance）

以下条目供自动化/评审核对，均可在不修改机器源前提下验证：

1. 文档 frontmatter 含 `doc_id: TD03-WBS02-ENGINEERING-CONTENT-DOMAINS` 且 `normative_level: normative`。
2. 文档控制表（DOC-CONTROL）存在且 `doc_id`/修订/状态/基线四字段完整。
3. `content` 被显式枚举为 **12** 个工程内容域，且全部标记为 OPTIONAL。
4. 12 域命名与 Authority #1348 一致：`settings`/`definitions`/`objects`/`applications`/`presentation`/`data`/`behavior`/`monitoring`/`semantics`/`resources`/`releaseConfig`/`provenance`。
5. 文档声明「跨域一致性目录不在 ProjectDocument 聚合根内」，并指明其由加载/校验阶段派生。
6. 文档声明根 envelope 仅 7 个（与 WBS-01 一致），`content` 为其中之一，未新增 root sibling。
7. 文档保留 WBS-03 接口：`content.resources` 为工程自有资源逻辑清单，`references` 为外部依赖唯一 owner。
8. 内部同包引用（如 `HyProjectPageRef`/`HyProjectTagRef`/`HyProjectBindingRef`）被声明为不进入 `references`。
9. TD-04 边界被显式声明：`IdentityRef`/`VersionRequirement` 具体编码由 TD-04 冻结，本文不定义。
10. `#1348 comment 5355615292` 与 TD-03/TD-04 接口 note `#1347 comment 5302413354` 在 trace_links / 约束与限制中被引用。
11. 无 JSON/YAML examples、示例载荷或具体工程实例（无实例红线）。
12. 机器事实（`project-document.schema.json`/`EngineeringModels.h`/`HyProjectDocument.h`/`Project.h`）仅以只读方式在 §2 M 表中引用，未发起修改。

---

## 相关文档与追踪

- 上位 Authority：
  - `docs/zh-CN/04-系统架构/ADR/ADR-HY-008-ProjectDocument持久化契约.md`
  - `docs/zh-CN/04-系统架构/ADR/ADR-HY-009-模型体系总体设计基线.md`
  - `docs/zh-CN/04-系统架构/Huayan模型体系设计.md`（#0.11 第 10 章、#0.13 第 12/14～17 章）
  - `HY-OD-002 V2.1`
  - `docs/zh-CN/04-系统架构/TD03-WBS01-ProjectDocument顶层Schema.md`
  - `TD-03 WBS-02 Coordinator Design Candidate`（#1348 comment `5355615292`）
  - `TD-03 WBS-02 Design Authority`（#1346 comment `5355603567`）
  - TD-03/TD-04 接口分工 note（#1347 comment `5302413354`）
- Parent：`#1346`（TD-03 总体）/ `#1314`（TD-03 立项）
- 关联：`docs/zh-CN/04-系统架构/TD03-WBS03-引用与资源组织.md`（WBS-03 `references`/`content.resources`）、`TD03-WBS05-Schema版本与兼容机制.md`、`TD03-WBS06-Contract-Fixtures`
- 既有机器事实（只读）：`schemas/project-document.schema.json`、`src/domain/include/huayan/domain/engineering/EngineeringModels.h`、`src/model/project-model/HyProjectDocument.h`、`src/domain/include/huayan/domain/project/Project.h`
- 被本 AT 退役的早前草稿：`docs/archive/TD03-WBS02-工程子域组织结构.md`（原 #2176/#2175，基于已 superseded 的 #1342；由本 #2192 取而代之）

## 修订记录

| 版本 | 日期 | 修订人 | 说明 |
| --- | --- | --- | --- |
| 0.1 | 2026-08-20 | 架构负责人 | 初稿，按 #1348 comment `5355615292`（Coordinator Design Candidate PASS）冻结 `content` 12 域组织、跨域一致性目录归属、内部/外部引用边界与 TD-03/TD-04 接口对齐；退役早前 #2176 同名草稿 |
