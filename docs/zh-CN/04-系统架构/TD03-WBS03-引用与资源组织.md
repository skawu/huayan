---
doc_id: TD03-WBS03-REFERENCE-RESOURCE-ORGANIZATION
title: TD-03 WBS-03 引用与资源组织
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
source_doc_id: TD03-WBS02-ENGINEERING-CONTENT-DOMAINS
source_commit: null
supersedes: []
trace_links: ["#1314", "#1347", "#2177", "ADR-HY-008", "ADR-HY-009", "TD03-WBS01-PROJECTDOCUMENT-TOP-SCHEMA", "TD03-WBS02-ENGINEERING-CONTENT-DOMAINS", "Huayan模型体系设计#0.13"]
generated_from: TD03-WBS01-PROJECTDOCUMENT-TOP-SCHEMA
---

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| TD03-WBS03-REFERENCE-RESOURCE-ORGANIZATION | 0.1 | 评审中 | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 |  | — | 2026-08-15 |
<!-- DOC-CONTROL:END -->

# TD-03 WBS-03 引用与资源组织

## 目的

把 `TD-03 WBS-03` Design Authority（`#1347` comment `5302412216`）已冻结的 **Reference 与 Resource 组织** 落成唯一正式架构设计文档。本 AT 只编码已批准设计、只读核对 Authority / Existing machine facts；不修改 canonical JSON Schema、C++、CMake、tests、workflow、.agents、HY-OD、ADR、模型体系正文或 WBS-01/02 已合并文档。

## 适用范围

- 适用对象：ProjectDocument 作为工程聚合根下，根 OPTIONAL `references` 的版本化引用组织，以及 `content.resources` 的工程自有资源组织；二者统一的解析契约。
- 适用环节：`references` 一级结构、stable identity 引用、version 要求、跨资源解析契约、资源归属与逻辑清单、引用/资源边界与唯一归属不变量。
- 不适用：root `schemaVersion/metadata/revision/content/validation/extensions` 职责（WBS-01）、`content` 12-domain 组织（WBS-02）、Stable ID / URI / Reference 的**具体编码字节方案**（WBS-03 仅用抽象 `IdentityRef` / `VersionRequirement`，编码交 TD-04）、revision/save/recovery（WBS-04）、兼容/迁移算法（WBS-05）、测试 fixture（WBS-06）、机器 Schema/C++ 落地。

## 目标读者

- 工程模型设计者与维护者
- Designer / Runtime 开发者
- 文档治理与配置管理角色
- 需要理解引用/资源边界与解析契约的评审与审计人员

## 约束与限制

- 本文**只读承载**以下上位 Authority，不得改写、重定义或覆盖其语义：
  - `ADR-HY-008-ProjectDocument持久化契约`（已生效，1.1；唯一目标机器事实源）
  - `ADR-HY-009-模型体系总体设计基线`（已生效，1.4；冻结模型语义）
  - 《Huayan 模型体系设计》#0.13 第 16 章（资产与复用）、第 14～17 章（工程聚合/工业应用/发布与运行投影）
  - `HY-OD-002 V2.1`（ProjectDocument 是工程持久化唯一逻辑根；Designer 编辑工程修订；生产 Runtime 消费已接纳 RuntimePackage）
  - `TD03-WBS01-PROJECTDOCUMENT-TOP-SCHEMA`（已生效 WBS-01 顶层契约）
  - `TD03-WBS02-ENGINEERING-CONTENT-DOMAINS`（已生效 WBS-02 content 子域）
  - `TD-03 WBS-03 Design Candidate`（#1347 comment `5302412216`）
- 本文不引入与 ADR-HY-009 冻结模型语义相冲突的内容；Schema/代码不得反向新增模型语义。
- 本文为 `评审中（in-review）` 状态的设计规范，冻结的是 WBS-03 `references`/`content.resources`/解析契约；TD-04 的 Identity/Version 具体编码不在本范围。
- 接口分工（#1347 comment `5302413354`）：本 WBS 用抽象 `IdentityRef` / `VersionRequirement` 表达引用意图；具体 identity/version 编码字节由 TD-04 WBS 冻结。HyIdentity / HyVersion / Reference 解析入口遵循该接口，本文不重新定义其编码。

## 1. 上位不变量

WBS-01 已冻结：ProjectDocument 根只有 7 个 canonical envelope；版本化外部依赖只能进入 OPTIONAL `references`。WBS-02 已冻结：`content.resources` 承载工程自有资源逻辑清单。WBS-03 不得新增 root sibling，不得修改其它 envelope 的既有职责。

`references` 与 `content.resources` 是工程"对外依赖"与"自有资源"的两种不同事实，必须分离；二者共享同一解析契约，但归属与生命周期不同。

## 2. `ProjectDocument.references` canonical 一级结构

```text
references (OPTIONAL)
├── assets?        : AssetReferenceList        # 外部资产库引用
├── packages?      : PackageReferenceList      # 外部 package 引用
├── models?        : ModelDefinitionReferenceList  # 外部模型定义引用
├── ontologies?    : OntologyReferenceList     # 外部本体/语义上下文引用
├── contexts?      : ContextReferenceList       # 其它外部上下文/环境引用
└── resolutions?   : ResolutionRecordList       # 解析记录/result projection (read-only)
```

`references` 整体 OPTIONAL；其下 6 个一级列表 OPTIONAL。以上列表均为"引用意图 + 版本要求"的声明，不是目标实体副本。

`resolutions` 只能保存已执行解析的只读结果投影（resolved locator/resolved version/resolved integrity），不得作为 primary source of truth；当声明与解析记录冲突，以声明为准并触发校验/告警。

## 3. `ReferenceSpec` 统一引用规范（每个列表项）

```text
ReferenceSpec
├── id            : IdentityRef           # stable identity ref (抽象)
├── kind          : ReferenceKind         # asset|package|model|ontology|context
├── version       : VersionRequirement    # 抽象版本要求, 非具体编码
├── scope         : ReferenceScope        # build|runtime (或二者)
├── requiredness  : ReferenceRequiredness # required|optional
├── integrity?    : IntegritySpec         # 可选完整性/校验要求
└── notes?        : string                # 人类可读说明, 非事实
```

- `id` 是抽象 stable identity reference，**不得**由 path / URI 字符串 / 名称 / 数组位置充当事实身份。
- `version` 是抽象版本要求（如 range / exact / min），具体编码由 TD-04。
- `scope` 标明该引用在工程构建期、运行期或两者所需。
- `requiredness` 标明缺失该引用是否阻断对应阶段。
- `integrity` 表达校验意图（hash/signature 抽象），不规定算法细节。

## 4. `ResourceManifest`（content.resources 工程自有资源）

```text
content.resources (OPTIONAL)
└── items? : ResourceItemList

ResourceItem
├── id         : IdentityRef      # 工程自有资源 stable identity (抽象)
├── kind       : ResourceKind     # 自有资源分类
├── locator?    : LocatorSpec     # 资源位置/解析意图 (抽象)
├── embedded?   : EmbeddedRef     # 仅指向 content/references 的引用, 不得内嵌 opaque/binary
├── size?      : SizeSpec         # 抽象大小/约束, 不承载实际字节
├── integrity? : IntegritySpec    # 校验意图
└── notes?     : string           # 人类可读说明
```

- `content.resources` 只保存工程自有资源的**逻辑清单与归属**，不保存外部 Asset/Package 版本依赖（那属于根 `references`）。
- `embedded` 只能引用已存在于 `content` 或 `references` 的资源，禁止把 opaque blob / binary 直接内嵌进 ResourceItem。
- 大资源物理组织/package 归属由 TD-04 定义；本 WBS 只冻结"逻辑归属 + 引用意图"。

## 5. Resolver Contract（统一解析契约）

解析契约对 `references` 与 `content.resources` 统一适用：

1. 解析输入 = `IdentityRef` + `VersionRequirement` + `scope`。
2. 解析结果投影写入对应 `resolutions`（只读），含 resolved locator / resolved version / resolved integrity / resolved-at / resolver-id。
3. 解析不允许用 implicit `latest` 作为稳定解析依据：version 要求为 `latest` 时必须显式标记，并在 Effective 校验中告警或禁止进入发布。
4. 不允许 silent fallback：当首选解析失败，不得静默改用其它 identity/version；必须显式失败并进入校验阻断。
5. 外部实体的 primary source of truth 在外部系统；ProjectDocument 内只有引用声明与只读解析投影。
6. 同一 `IdentityRef` 在同一 references 列表内不得重复声明为两个独立 primary 引用（唯一归属）。
7. 资源归属唯一：一个 ResourceItem 只属于 `content.resources`；外部资源依赖只走 `references`，不双重登记。
8. 解析投影不可作为发布基线的事实来源；发布以声明 + 已接纳 RuntimePackage 为准。

## 6. 边界与唯一归属不变量

- 外部 Asset / Package / 模型定义 / 本体 / 上下文版本锁 → root `references`（不是 `content.resources`）。
- 工程自有资源逻辑清单与归属 → `content.resources`。
- 稳定 identity 不得由路径/URI/名称/位置决定；`IdentityRef` 是抽象标识引用。
- 同一工程实体 ID 不得在 `references` 与 `content.resources` 各登记一次形成 shadow copy。
- consumer 可缓存派生投影，但缓存不进入 canonical ProjectDocument。
- `references.resolutions` 为只读投影，不反向成为 primary。

## 7. Current → Target 机器事实映射

当前 `schemas/project-document.schema.json` / `ProjectModel.h` / `HyProjectDocument.h` 仍是 Existing：

| # | Current（既有机器事实） | Target（WBS-03 目标） |
|---|---|---|
| M1 | root `assetReferences`（flat array） | `references.assets`（AssetReferenceList，每项 ReferenceSpec） |
| M2 | root `deploymentProfileRef`（单 ref） | 按语义拆分：外部 profile identity/version → `references.contexts`；环境无关发布意图 → `content.releaseConfig`（WBS-02） |
| M3 | `model.adapterMappings` / `model.tagBindings` 内含外部 endpoint/asset 引用 | 相应外部依赖 → `references.packages`/`references.assets`；binding 语义仍归 WBS-02 `content.data` |
| M4 | `ProjectModel.h` / `HyProjectDocument.h` 内 resource/project 字段散列 | 自有资源 → `content.resources.items`；外部依赖 → `references` |
| M5 | legacy `project.schema.json` 的 `dataSources`（含 endpoint+version） | 外部数据源依赖 → `references.packages`/`references.assets`；数据连接语义归 WBS-02 `content.data` |
| M6 | 当前无统一 `IdentityRef`/`VersionRequirement` | 抽象引用规范由 WBS-03 冻结；具体编码交 TD-04 |
| M7 | 当前无 `resolutions` 只读投影 | WBS-03 解析投影结构 |
| M8 | 当前解析隐含 `latest`/fallback 行为 | 显式 `latest` 标记 + 禁止 silent fallback（Resolver Contract 3/4） |

Legacy `schemas/project.schema.json` 仅兼容输入，其 `dataSources/assets` 映射同上；不得让 legacy root shape 反向成为 WBS-03 Authority。

## 8. Existing Gap Ledger

| Gap | Current（既有机器事实） | Target / Handoff |
|---|---|---|
| G1 | root `assetReferences` 为 flat array，无统一 ReferenceSpec | `references.assets` 等列表，每项符合 ReferenceSpec |
| G2 | `deploymentProfileRef` 单 ref 混淆外部 profile 与发布意图 | 拆分到 `references.contexts` 与 `content.releaseConfig` |
| G3 | 外部 endpoint/asset/package 散落在 model binding 与 dataSources | 外部依赖统一进入 `references` |
| G4 | 无 `content.resources` 自有资源逻辑清单 | WBS-03 引入 `content.resources.items` |
| G5 | 资源内嵌 opaque/binary 风险 | ResourceItem.embedded 只能引用 content/references，禁止内嵌 opaque/binary |
| G6 | 无抽象 `IdentityRef`/`VersionRequirement` | WBS-03 抽象引用规范；编码交 TD-04 |
| G7 | 无 `resolutions` 只读投影，解析结果无处承载 | WBS-03 `references.resolutions` |
| G8 | 解析隐含 latest/fallback | Resolver Contract 显式 latest 标记 + 禁止 silent fallback |
| G9 | 同一 asset/package 可能在 references 与 resources 双重登记 | 唯一归属不变量（第 6 节） |
| G10 | `ProjectModel.h`/`HyProjectDocument.h` 不同 Existing shape | 均不得反向定义 target；代码向 WBS-03 目标收敛 |
| G11 | legacy project schema 的 dataSources/assets 是 compatibility shape | 非 target；仅兼容输入，不反向成为 Authority |
| G12 | 当前无机械检查能证明"引用唯一归属 + 无 implicit latest" | 唯一归属/解析约束（第 5/6 节）由下位校验/工具落实，本 WBS 只冻结规则 |

不得把 Gap 反向写成 Target 许可。

## 9. Explicit non-scope

本 WBS 不定义：
- `IdentityRef` / `VersionRequirement` 的具体字节编码（交 TD-04）；
- 具体 URI/URN/路径 scheme；
- resolver 网络/存储实现；
- resource 物理嵌入/package manifest 细节（TD-04）；
- revision/save/journal/atomic recovery（WBS-04）；
- schema compatibility/migration algorithm（WBS-05）；
- RuntimeSnapshot/RuntimePackage 内部结构；
- 机器 Schema/C++ 实际改造。

## 10. 无实例红线（No-Instance Red Line）

继承 ADR-HY-008：
- 正式文档禁止完整或局部 ProjectDocument JSON/YAML 实例；
- 禁止具体 asset/package/ontology/model/context 引用值、具体 locator、具体 hash、具体 endpoint；
- 禁止复制 tests fixture；
- 规范性伪 IDL、字段/域名、抽象 `IdentityRef`/`VersionRequirement`、约束常量不视为具体实例。

## 11. Mechanical Acceptance（机器可验收）

- references canonical top-level slots = 6（assets/packages/models/ontologies/contexts/resolutions）；
- references required top-level slots = 0（整体 OPTIONAL）；
- ReferenceSpec required fields = 2（id, kind）或（id, version）按 kind；
- ReferenceSpec optional fields = 5；
- resource manifest scope = 1（content.resources）；
- resource item required fields = 1（id）；
- resolver contract rules = 8；
- implicit `latest` as stable resolution = 0（必须显式标记）；
- silent fallback on resolve failure = 0；
- external asset/package/version lock in content.resources = 0；
- path/URI/name as stable identity = 0；
- embedded opaque/binary in ResourceItem = 0；
- WBS-03 introduced ProjectDocument root siblings = 0；
- Current→Target mapping rows = 8 canonical existing mappings；
- Existing Gap Ledger >= 12；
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
  - `docs/zh-CN/04-系统架构/TD03-WBS02-工程子域组织结构.md`
  - `TD-03 WBS-03 Design Candidate`（#1347 comment `5302412216`）
  - TD-03/TD-04 接口分工 note（#1347 comment `5302413354`）
- Parent：`#1347`（TD-03 WBS-03 候选）/ `#1314`（TD-03 总体）
- 下游接口：TD-04 WBS（Identity/Version 具体编码）
- 关联既有：`docs/zh-CN/04-系统架构/TD02-WBS05-架构依赖红线与自动检查方案.md`（同类架构文档范式）
- 既有机器事实（只读）：`schemas/project-document.schema.json`、`schemas/project.schema.json`、`src/domain/include/huayan/domain/engineering/ProjectDocument.h`、`src/domain/include/huayan/domain/engineering/ProjectModel.h`、`src/model/project-model/HyProjectDocument.h`

## 修订记录

| 版本 | 日期 | 修订人 | 说明 |
| --- | --- | --- | --- |
| 0.1 | 2026-08-15 | 架构负责人 | 初稿，按 #1347 comment 5302412216 冻结 references 6-slot / ResourceManifest / Resolver Contract / 12 Gap Ledger |
