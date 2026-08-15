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
trace_links: ["#1314", "#1343", "#1347", "#2177", "ADR-HY-008", "ADR-HY-009", "TD03-WBS01-PROJECTDOCUMENT-TOP-SCHEMA", "TD03-WBS02-ENGINEERING-CONTENT-DOMAINS", "Huayan模型体系设计#0.13"]
generated_from: TD03-WBS02-ENGINEERING-CONTENT-DOMAINS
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

把 `TD-03 WBS-03` Coordinator Design Candidate（`#1343` comment `5302412216`，Design Authority PASS）已冻结的 **Reference / Resource 组织** 落成唯一正式架构设计文档。本 AT 只编码已批准设计、只读核对 Authority / Existing machine facts；不修改 canonical JSON Schema、C++、CMake、tests、workflow、.agents、HY-OD、ADR、模型体系正文或 WBS-01/02 已合并文档。

## 适用范围

- 适用对象：ProjectDocument 作为工程聚合根下，根 OPTIONAL `references` 的**外部版本化依赖唯一声明/锁定 owner**，以及 `content.resources` 的工程自有资源描述组织；二者统一的解析契约。
- 适用环节：`references` 作为 EXTERNAL 依赖唯一 owner 的语义、`content.resources` 的 EngineeringResourceDescriptor、requiredness/scope、确定性 fail-closed 解析、完整性、导出/导入闭包。
- 不适用：root `schemaVersion/metadata/revision/content/validation/extensions` 职责（WBS-01）、`content` 12-domain 组织（WBS-02）、`IdentityRef`/`VersionRequirement` 的**具体字节编码**（交 TD-04）、revision/save/recovery（WBS-04）、兼容/迁移算法（WBS-05）、测试 fixture（WBS-06）、机器 Schema/C++ 落地、package 文件格式细节。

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
  - `TD-03 WBS-03 Coordinator Design Candidate`（#1343 comment `5302412216`）
  - TD-03/TD-04 接口分工 note（#1347 comment `5302413354`）
- 接口分工（#1347 comment `5302413354`）：本 WBS 冻结容器语义/requiredness/scope/解析规则/版本锁定要求/资源组织/完整性；`IdentityRef`/`VersionRequirement` 具体编码字节由 TD-04 冻结。本文不重新定义其编码。
- 本文不引入与 ADR-HY-009 冻结模型语义相冲突的内容；Schema/代码不得反向新增模型语义。
- 本文为 `评审中（in-review）` 状态的设计规范，冻结的是 WBS-03 `references` 外部依赖 owner + `content.resources` + 解析契约；TD-04 的 Identity/Version 具体编码不在本范围。
- 本文不修改、不覆盖 #1343 comment `5302412216` 已冻结设计；修复以 Authority 为准，不扩权修改 Authority。

## 1. 上位不变量

WBS-01 已冻结：ProjectDocument 根只有 7 个 canonical envelope；**外部版本化依赖唯一声明/锁定 owner = OPTIONAL `references`**。WBS-02 已冻结：`content.resources` 承载工程自有资源逻辑清单。WBS-03 不得新增 root sibling，不得修改其它 envelope 的既有职责。

`references` 与 `content.resources` 是工程"对外依赖"与"自有资源"的两种不同事实，必须分离；二者共享同一解析契约，但归属与生命周期不同。

## 2. root `references`：EXTERNAL 版本化依赖唯一 owner（不扩权）

`#1343`/#2177 只冻结：**root `references` 是 EXTERNAL 版本化依赖的唯一声明/锁定 owner**，至少覆盖以下外部依赖类别：

- 外部 definition/model（外部模型定义 / 模型库版本锁）
- 外部 asset / AssetPackage（资产 / 资产包版本锁）
- 外部 ontology / semantic-context（本体 / 语义上下文版本锁）
- 外部 immutable resource（外部不可变资源版本锁）
- 其它经批准的外部版本化依赖

`references` 不得拆分为 assets/packages/models/ontologies/contexts/resolutions 等预定一级列表（不得扩权成 6 个 canonical slot）；其内部结构在机器落地时由统一 `ReferenceSpec` 表达，不预先固化一级 key。

INTRA_PROJECT 引用（工程内 domain 间引用）**不进 root `references` 重复登记**；它们直接在 `content` 各 domain 内以 `IdentityRef` 表达。

content domain 若引用外部元素，必须通过 root `references` 中的 dependency lock + target identity 解析，**禁止在各 domain 重复 version / source / locator 锁定**。

Resolution Result 是派生 validation fact（解析投影），不是第二事实源，也不得进入 root `validation` 作为独立落盘字段；**不得自创 `references.resolutions` canonical slot**。Resolution Result 只作为派生 validation fact、非第二 Authority，具体承载交下位设计；本文不保留"列表分类可机器派生""Resolution Result 可进入 root validation"等 Candidate 未冻结的落盘推断。

## 3. `ReferenceSpec` 冻结伪 IDL（严格恢复 #1343/#2177）

```text
ReferenceSpec
├── scope               : INTRA_PROJECT | EXTERNAL
├── requirement         : REQUIRED | OPTIONAL
├── targetKind          : ReferenceTargetKind
├── targetIdentity      : IdentityRef
├── versionRequirement? : VersionRequirement
├── resolvedVersion?    : ConcreteVersion
├── dependencyRef?      : RootExternalDependencyRef
├── locatorHints?       : LocatorHint[*]
└── integrity?          : IntegrityExpectation
```

- `scope`：`INTRA_PROJECT`（工程内）或 `EXTERNAL`（外部版本化依赖）；不是 build/runtime。
- `requirement`：`REQUIRED` 或 `OPTIONAL`，属于**消费关系**（该引用是否被本工程必须消费），不是生命周期阶段。
- `targetIdentity` 是抽象稳定身份引用，**不得**由 path / URI 字符串 / 名称 / 数组位置 / 协议地址充当事实身份；具体编码交 TD-04。
- `versionRequirement` 是抽象版本要求，具体编码由 TD-04；本文不自行冻结 version range/exact/min 等版本语法，版本语法/版本体系交 TD-04/WBS-05。
- `resolvedVersion` 为 `ConcreteVersion`（解析得到的实际版本，派生，非事实源）；`dependencyRef` 为 `RootExternalDependencyRef`（指向 root `references` 中的外部根依赖条目）；`locatorHints` 为 `LocatorHint[*]`（仅定位提示，不作为身份/权威来源）；`integrity` 为 `IntegrityExpectation`（算法标记的内容摘要期望，V0.0 至少 SHA-256）。以上可选字段不反向成为 primary 事实。

## 4. `content.resources`：EngineeringResourceDescriptor（严格恢复 #1343/#2177）

```text
EngineeringResourceDescriptor
├── identity       : IdentityRef
├── kind           : ResourceKind
├── mediaType      : MediaType
├── sizeBytes?     : Integer
├── digest         : ContentDigest
└── packageLocator : PackageLocatorHint
```

- `content.resources` 只保存工程自有资源的**逻辑描述（descriptor）**，不保存外部 Asset/Package 版本依赖（那属于根 `references`）；`content.resources` 拥有上述 `EngineeringResourceDescriptor` 集合，不另设未经 Candidate 冻结的 `items?` 具体容器 property。
- `digest` 为 **REQUIRED**：`ContentDigest`（algorithm-tagged content digest），V0.0 至少 SHA-256；digest 不替代 identity/version。
- `packageLocator` 为固定字段（非 optional）：`PackageLocatorHint`，包内/外置位置提示，仅 hint。
- generic opaque / binary payload **不得内嵌 ProjectDocument**；project-owned payload 外置，Document 只存 descriptor。
- 其它 domain 按 resource `identity` 引用资源；path / package-relative locator 仅作 hint，不作为权威定位。
- 小型结构化工程语义应进入所属 canonical domain（WBS-02），**不得转成 generic inline/base64** 塞入 `content.resources`。
- 外部 Asset / Package / external immutable resource 归 root `references`（第 2 节），不进 `content.resources`。
- package 物理组织细节不归 TD-04；TD-04 此接口只负责 Identity/Version 编码。

## 5. Required / Optional + Resolver Contract（确定性 fail-closed）

**阶段语义：**
- `Draft`：`REQUIRED`/`OPTIONAL` 均可暂时 unresolved，但必须显式记录为待解决问题（不可静默视为已解决）。
- `Validated` / `Effective`：所有 `REQUIRED` 必须 `Resolved`；`OPTIONAL` 缺失保留 `Absent`/`Unresolved`（不阻断，但显式标注）。
- `Effective` 已 resolved 的 external dependency 必须带 **concrete version + source / resolution context**。

**Resolver 固定 8 步（严格恢复 #2177）：**
1. 确定 `scope`（`INTRA_PROJECT`/`EXTERNAL`）与 `targetKind`；
2. 解析 `targetIdentity` 为稳定 `IdentityRef`（不回退到 name/path/URI）；
3. `targetKind` 校验（类型与引用一致）；
4. 外部依赖定位到 root `references` 唯一 external root dependency 声明（`dependencyRef`）；
5. 应用 `versionRequirement` 求 `concrete version`（禁止 implicit latest/current/newest）；
6. `locatorHints` 仅作定位 hint，不替代 identity/version 权威；
7. 对资源/不可变内容执行 `integrity`（`ContentDigest`）校验；
8. 产出显式 Resolution Result。

（Effective 可复现性要求：`Effective` 前已 resolved 的 external dependency 必须记录 concrete version + source + resolution context + consistency evidence；该 source / resolution context 是 Resolution Result 的派生可复现性字段，不占用上述 8 个固定步骤。）

**Resolution Result 至少六类：**
`Resolved` / `Unresolved` / `Missing` / `VersionConflict` / `KindMismatch` / `IntegrityFailed`。
授权失败 / 可访问性失败**不得伪装成 `Missing`**（须单独显式状态，不掩盖权限问题）。

**禁止行为（deterministic fail-closed）：**
- 禁止 name / path / URI / protocol-address 作为 fallback 身份；
- 禁止 implicit `latest` / `current` / `newest` 选择（implicit latest selection = 0）；
- 禁止本地已有版本静默采用（无显式 versionRequirement 匹配时不得采用本地版本）；
- 禁止网络 / 缓存失败静默切源；
- 禁止解析失败后沿用旧 target。

## 6. 引用终点与版本规则（严格编码 #2177）

### 6.1 正式引用终点

继承模型 0.13 §20.1：引用最终必须解析到正式身份终点，例如定义及具体版本、定义内部元素、对象实例/正式成员、能力/能力元素、工业应用元素、本体概念/语义关系/映射、资产具体版本、工程修订等。名称、路径、URI、协议地址只可导航或外部映射，不得充当稳定身份或解析终点。

### 6.2 版本规则

继承模型 0.13 §10.6 / §19.2：
- `Draft` 可使用受控 `versionRequirement`；
- `Effective` 前必须解析并记录 `concrete version`、`source`、`resolution context` 与一致性证据（consistency evidence）；
- `versionRequirement` 的 range 只表示候选集合，不表示已选定；
- 禁止"最新版"（implicit latest/current/newest = 0）；
- 版本语法、产品/资产/Schema 版本关系由 TD-04/WBS-05 冻结，本 WBS 不定义 SemVer 等具体格式。

## 7. Integrity（补齐）

- 所有摘要为 **algorithm-tagged content digest**；V0.0 至少 SHA-256。
- digest 不替代 identity / version；digest mismatch ⇒ `IntegrityFailed`。
- `REQUIRED` resource 的 `Missing` / `IntegrityFailed` 阻断 `Validated` / `Effective` / `Release`。
- `OPTIONAL` failure 显式降级，**不得静默用旧缓存**；缓存只能以 resolved identity/version/digest 为 key 的派生缓存，不反向成为事实源。

## 8. Package / Import-Export Closure（补齐整节）

- 所有摘要为 **algorithm-tagged content digest**；V0.0 至少 SHA-256。
- digest 不替代 identity / version；digest mismatch ⇒ `IntegrityFailed`。
- `REQUIRED` resource 的 `Missing` / `IntegrityFailed` 阻断 `Validated` / `Effective` / `Release`。
- `OPTIONAL` failure 显式降级，**不得静默用旧缓存**；缓存只能以 resolved identity/version/digest 为 key 的派生缓存，不反向成为事实源。

## 7. Package / Import-Export Closure（补齐整节）

- 导出 / 打包 manifest 是 root `references` + `content.resources` 的**派生运输清单**，不是 Authority。
- `REQUIRED` project-owned members 进入闭包；external dependencies 记录 locked identity/version/source/integrity，**不复制为工程自有资源**。
- 导入先校验 manifest / digest / dependencies，再物化；缺失 / 损坏不得生成"表面有效"工程。
- 具体 package 文件格式 non-scope（由后续工程包设计落地），本 WBS 只冻结语义闭包与校验顺序。

## 9. Current → Target 机器事实映射（严格回到 #1343/#2177 evidence）

当前 `schemas/project-document.schema.json` / `ProjectModel.h` / `HyProjectDocument.h` 仍是 Existing：

| # | Current（既有机器事实） | Target（WBS-03 目标） |
|---|---|---|
| M1 | root `assetReferences`（assetId/assetVersion/packageId） | 进入 root `references` 外部依赖条目（targetKind=asset/assetPackage, targetIdentity/versionRequirement 抽象） |
| M2 | root `deploymentProfileRef`（profileId/profileVersion） | 外部 profile identity/version lock → root `references`；环境无关 release intent → `content.releaseConfig`（WBS-02） |
| M3 | `ProjectModel::ModelPage.layoutPath` | presentation 按 `content.resources` resource `identity` 引用；`layoutPath` 仅作 locator hint，不充当定位权威 |
| M4 | legacy `pages/theme/resource-path` | presentation / resource descriptor 的 compatibility input（路径仅 hint），不反向成为 Authority |
| M5 | 协议地址 / adapter mapping（`model.adapterMappings`） | 仍属 `content.data`（WBS-02），不是 Resource / Identity；本 WBS 不迁移为 references |

Legacy `schemas/project.schema.json` 仅兼容输入，其 `dataSources/assets` 映射同上；不得让 legacy root shape 反向成为 WBS-03 Authority。

（删除此前将 `adapterMappings`/`tagBindings` 推断为外部 endpoint/asset 引用、将 legacy `dataSources` 推到 packages/assets 的扩权映射——无 Authority 支持。）

## 10. Existing Gap Ledger（严格 #2177 G1~G12 语义）

| Gap | Current（既有机器事实） | Target / Handoff |
|---|---|---|
| G1 | 无统一的 root external dependency registry | root `references` 作为 EXTERNAL 版本化依赖唯一 owner |
| G2 | `assetReferences` 缺 requiredness/source/integrity/解析上下文 | root `references` 覆盖 definition/model、asset/assetPackage、ontology/semantic-context、external immutable resource，且每条带 requiredness/source/integrity/resolution context |
| G3 | `deploymentProfileRef` 混淆外部 profile 与发布意图 | 拆分到 `references`（外部 lock）+ `content.releaseConfig`（环境无关意图） |
| G4 | `ModelPage.layoutPath` 路径定位资源 | resource 以 `identity` 引用，`layoutPath` 仅 locator hint |
| G5 | required/optional 未形式化 | ReferenceSpec.requirement = REQUIRED/OPTIONAL |
| G6 | deterministic fail-closed resolver 尚无统一合同 | 确定性 fail-closed Resolver Contract（8 步 + 禁止项）统一落地 |
| G7 | 无 concrete-version lock，无 no-latest | Effective 外部依赖须 concrete version + source；implicit latest selection=0 |
| G8 | `content.resources` manifest 缺失 | EngineeringResourceDescriptor（digest required） |
| G9 | payload 可能内嵌 ProjectDocument | project-owned payload 外置；Document 只存 descriptor；禁止 generic opaque/binary 内嵌 |
| G10 | 无 digest/integrity | algorithm-tagged digest（SHA-256 起），digest mismatch⇒IntegrityFailed |
| G11 | 无导出/导入闭包校验 | Package/import-export closure（第 8 节） |
| G12 | unresolved-required / broken-resource 统一 Mechanical Gate 尚未落地 | 统一 Mechanical Acceptance（第 11 节）由下位校验/工具落实 |

不得把 Gap 反向写成 Target 许可。

## 11. Mechanical Acceptance（机器可验收，固定集合）

- reference scopes = 2（INTRA_PROJECT / EXTERNAL）；
- requiredness values = 2（REQUIRED / OPTIONAL）；
- root `references` external dependency owner = exactly 1；
- intra-project refs duplicated into root `references` = 0；
- name / path / URI / protocol-address as stable identity = 0；
- implicit latest selection = 0；
- Effective required unresolved refs = 0；
- Effective resolved external dependency without concrete version / source = 0；
- external Asset / Package in `content.resources` = 0；
- generic opaque / binary embedded in ProjectDocument = 0；
- project-owned resource descriptor owner `content.resources` = exactly 1；
- required package resource without integrity digest = 0；
- export manifest parallel Authority = 0；
- hidden network / cache fallback = 0；
- Existing Gap Ledger >= 12；
- concrete ProjectDocument JSON/YAML instance in formal doc = 0；
- machine schema / code mutation = 0。

## 12. Explicit non-scope

本 WBS 不定义：
- `IdentityRef` / `VersionRequirement` 具体字节编码（交 TD-04）；
- 具体 URI/URN/路径 scheme；
- resolver 网络/存储实现；
- package 文件格式细节（TD-04 此接口只负责 Identity/Version）；
- revision/save/journal/atomic recovery（WBS-04）；
- schema compatibility/migration algorithm（WBS-05）；
- RuntimeSnapshot/RuntimePackage 内部结构；
- 机器 Schema/C++ 实际改造。

## 13. 无实例红线（No-Instance Red Line）

继承 ADR-HY-008：
- 正式文档禁止完整或局部 ProjectDocument JSON/YAML 实例；
- 禁止具体 asset/package/ontology/model/context 引用值、具体 locator、具体 hash、具体 endpoint、具体 layoutPath 值；
- 禁止复制 tests fixture；
- 规范性伪 IDL、字段/域名、抽象 `IdentityRef`/`VersionRequirement`、`EngineeringResourceDescriptor` 结构、约束常量不视为具体实例。

## 相关文档与追踪

- 上位 Authority：
  - `docs/zh-CN/04-系统架构/ADR/ADR-HY-008-ProjectDocument持久化契约.md`
  - `docs/zh-CN/04-系统架构/ADR/ADR-HY-009-模型体系总体设计基线.md`
  - `docs/zh-CN/04-系统架构/Huayan模型体系设计.md#0.13`（第 14～17 章）
  - `HY-OD-002 V2.1`
  - `docs/zh-CN/04-系统架构/TD03-WBS01-ProjectDocument顶层Schema.md`
  - `docs/zh-CN/04-系统架构/TD03-WBS02-工程子域组织结构.md`
  - `TD-03 WBS-03 Coordinator Design Candidate`（#1343 comment `5302412216`）
  - TD-03/TD-04 接口分工 note（#1347 comment `5302413354`）
- Parent WBS：`#1343`（TD-03 WBS-03 候选）/ `#1314`（TD-03 总体）
- Cross-TD interface note：`#1347`（TD-04 WBS-01，仅接口分工，非 Authority）
- 关联既有：`docs/zh-CN/04-系统架构/TD02-WBS05-架构依赖红线与自动检查方案.md`（同类架构文档范式）
- 既有机器事实（只读）：`schemas/project-document.schema.json`、`schemas/project.schema.json`、`src/domain/include/huayan/domain/engineering/ProjectDocument.h`、`src/domain/include/huayan/domain/engineering/ProjectModel.h`、`src/model/project-model/HyProjectDocument.h`

## 修订记录

| 版本 | 日期 | 修订人 | 说明 |
| --- | --- | --- | --- |
| 0.1 | 2026-08-15 | 架构负责人 | 按 #1343 comment 5302412216 冻结 references 外部依赖唯一 owner + ReferenceSpec/EngineeringResourceDescriptor 冻结伪 IDL + 8 步 fail-closed Resolver Contract + Integrity + Package closure + G1~G12 + Mechanical Acceptance 固定集合；并据 Coordinator Review 4943965280、5303063727 机械对齐（字段名、章节编号、root references 收紧、修订记录合并） |
