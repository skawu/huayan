---
doc_id: TD03-WBS05-SCHEMA-VERSION-COMPATIBILITY
title: TD-03 WBS-05 Schema 版本与兼容机制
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
source_doc_id: TD03-WBS04-SAVE-TRANSACTION-RECOVERY-CONTRACT
source_commit: null
supersedes: []
trace_links: ["#1314", "#1345", "#2186", "#1315", "#1349", "#1350", "#1351", "ADR-HY-008", "ADR-HY-009", "TD03-WBS01-PROJECTDOCUMENT-TOP-SCHEMA", "TD03-WBS02-ENGINEERING-CONTENT-DOMAINS", "TD03-WBS03-REFERENCE-RESOURCE-ORGANIZATION", "TD03-WBS04-SAVE-TRANSACTION-RECOVERY-CONTRACT", "Huayan模型体系设计#0.13"]
generated_from: TD03-WBS04-SAVE-TRANSACTION-RECOVERY-CONTRACT
---

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| TD03-WBS05-SCHEMA-VERSION-COMPATIBILITY | 0.1 | 评审中 | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 |  | — | 2026-08-20 |
<!-- DOC-CONTROL:END -->


# TD-03 WBS-05 Schema 版本与兼容机制

## 目的

为 ProjectDocument 定义 persistence schema 自身的版本与兼容机制：SchemaVersion 语义、MAJOR/MINOR/PATCH 兼容含义、reader/writer 方向兼容与支持区间、unknown core / extensions round-trip 规则、ProjectDocument 四级 compatibility outcome、source→target schema 迁移判定、以及 schemaVersion 与 product/dialect/revision/runtime 的版本轴边界。

## 适用范围

TD-03 WBS-05 唯一正式设计交付物；适用 ProjectDocument persistence schema 的版本与兼容契约。不适用于 TD-04 跨工件版本关系（#1349）、迁移 plan/execution 接口（#1350）、公共兼容阻断/审计框架（#1351）、generic asset/model 兼容算法或 identity/version 编码。

## 目标读者

架构负责人、ProjectDocument schema/parser/writer 实现者、TD-04 跨工件版本与迁移实现者、Designer/Runtime 消费方、发布与质量保障。

## 约束与限制

- 仅定义 ProjectDocument schema-specific 契约，不冻结 TD-04 迁移接口/DSL、generic 兼容算法、Identity/version 编码；
- 不修改 canonical JSON Schema、C++ parser/writer、迁移器、tests、CMake、workflow、`.agents`、HY-OD、ADR、模型体系正文、WBS-01~04 已合并正式文档或 TD-04 WBS 正文；
- 不承载任何具体 ProjectDocument JSON/YAML instance（无实例红线）。

## 1. Authority Lineage（正文必须显式）

1. WBS-01 冻结 root REQUIRED `schemaVersion`、规范化 `MAJOR.MINOR.PATCH` 表示，以及 `closed core + explicit extension surface + fail-closed future core`；兼容含义、支持区间与迁移判定交 WBS-05。
2. WBS-04 冻结 committed-head exactly-one 与 atomic save；schema migration 若形成新工程修订必须服从同一原子提交契约。
3. ADR-HY-008 冻结 canonical machine source、legacy 单向转换、JSON Schema dialect 升级前置条件。
4. 模型 0.13 / ADR-HY-009 冻结方向兼容、具体版本锁定、显式迁移、失败关闭、历史不重写。
5. #1345 comment `5354948406` 是本 WBS Design Authority。
6. #1349 comment `5354949978`：TD-04 WBS-03 只消费 schema-specific version contract 建跨工件版本关系，不重定义 Schema MAJOR/MINOR/PATCH。
7. #1351 comment `5354951065`：TD-04 WBS-05 公共兼容/阻断框架消费本 WBS schema-specific outcome；D7 Unresolved 仍 fail-closed。

## 2. TD-03 WBS-05 / TD-04 边界（固定）

**WBS-05 owns ProjectDocument schema-specific semantics：**
- SchemaVersion；
- MAJOR/MINOR/PATCH；
- reader/writer direction compatibility；
- unknown canonical core / extensions preservation；
- ProjectDocument four-level compatibility outcome；
- source→target schema migration requirement；
- product/schema/dialect/revision/runtime-version boundary。

**TD-04 WBS-03 #1349** owns cross-artifact version relationship/traceability。
**TD-04 WBS-04 #1350** owns common Migration Plan / Execution interface and execution facts。
**TD-04 WBS-05 #1351** owns common compatibility blocking/audit framework across model/asset/schema。

不得在本 AT 定义 generic asset/model compatibility algorithm、migration DSL 或 identity/version identity encoding。

## 3. SchemaVersion（固定）

```text
SchemaVersion = MAJOR.MINOR.PATCH
```

必须严格：
- exactly 3 non-negative decimal integer components；
- 规范表示除单个 `0` 外不得有 leading zero；
- compare = numeric tuple，lexical compare 禁止；
- 只表示 ProjectDocument persistence contract version；
- 不等于 Product Version / engineering revision / asset/model version / RuntimePackage version / JSON Schema `$schema` dialect / validator version。

首个 canonical ProjectDocument schema version 的生效必须同时表达两条 Authority 原义：

1. **当前 `schemas/project-document.schema.json` 仍是 pre-freeze Existing machine shape**：它不因文件存在而自动获得任何猜测的 canonical numeric version；在 WBS-01~06 契约完成并首次统一 machine landing 之前，该文件身份为 pre-canonical Existing / LegacyProjectV0，不是 canonical `1.0.0`。
2. **只有 TD-03 WBS-01~06 契约完成并首次统一 machine landing 后，首个 canonical ProjectDocument persistence schema version 才是 `1.0.0`**：canonical `1.0.0` 是契约冻结 + 首次统一 landing 的结果，不是当前既有文件预先具备的身份。

pre-canonical Existing / LegacyProjectV0 不得被补一个猜测版本后直接当 canonical；在首次统一 landing 完成前，不得声称任何工程已处于 canonical `1.0.0` 写状态。

## 4. MAJOR / MINOR / PATCH 语义

#### PATCH
- 仅 schema/tool bug 修复且**不改变哪些 ProjectDocument 被接受、如何解释、如何 round-trip** 属于 PATCH。
- PATCH 必须满足同 MAJOR.MINOR 内双向直接读写，无迁移、无语义损失。

#### MINOR
MINOR 表示**向后兼容的 additive schema evolution**：
- 任一在前一 MINOR 下有效的 canonical ProjectDocument，必须可被新 MINOR reader/writer 直接读取、验证和保存，且不需要迁移、不改变既有语义；
- 可以新增 OPTIONAL canonical capability，但缺失时必须有明确的既有语义，不能通过隐式新默认改变旧工程含义；
- 可以增加受控 namespaced extension contract；
- 不保证“新 MINOR 文件可被旧 writer 安全编辑保存”。forward write 仍受 §7 unknown/future-core 规则约束。

以下变化不得归 MINOR：删除/重命名 canonical core 字段、把 OPTIONAL 变 REQUIRED、收紧导致旧有效文档失效的约束、改变 enum/字段既有含义、改变 primary ownership/identity/reference semantics、改变 absence/default 语义、要求旧工程迁移后才可成立。

#### MAJOR
任何会让旧 canonical 文档无法保持原语义直接读写的 schema change 必须提升 MAJOR，包括上述禁止归 MINOR 的变化。
MAJOR mismatch **绝不自动 Compatible**；只能由显式 compatibility rule 判为 Migration Required / Breaking / Unsupported。

## 5. Compatibility 是方向 + 操作上下文，不由版本号单独推断

必须分别判断：
- **Read**：当前 consumer 是否能理解 source schema；
- **Edit/Save**：是否能在不丢失 source 语义的前提下重新写入；
- **Migrate**：是否存在显式 source→target migration path；
- **Effective/Release**：是否已处在当前产品允许的 canonical writable schema，并完成所需迁移和校验。

同 MAJOR 不是自动兼容证明；版本号只参与 rule selection，最终必须使用明确兼容规则。

## 6. ProjectDocument 四级 Compatibility Outcome

为满足 TD-03 / TD-04 固定四级门禁，ProjectDocument schema-level outcome exactly 4：

1. **COMPATIBLE（兼容）**：source 可被 target consumer 直接理解；所请求操作无需 migration，round-trip 无语义损失。
2. **MIGRATION_REQUIRED（需迁移）**：source 被识别，存在明确、受支持、可验证的 source→target migration path；迁移成功前不得按 target writable schema 保存/发布。
3. **BREAKING（破坏性）**：source/target 关系已知，但无法通过自动/既定迁移保持要求语义、身份连续性或约束；需要受控人工设计决策/转换，禁止普通打开即改写。
4. **UNSUPPORTED（不支持）**：当前产品/toolchain 对该 source schema 没有受支持 reader/migrator/support policy；必须 fail-closed。

与 D7 的关系：
- COMPATIBLE 对应 `Compatible`；
- MIGRATION_REQUIRED 是 `Conditionally Compatible` 的 schema-specific 子集；
- BREAKING 属 `Incompatible`；
- UNSUPPORTED 是 product/tool support gate，不伪装成语义 Compatible。

D7 的 `Unresolved` 仍保留为 **assessment 未能得出上述四级 outcome 的状态**（例如缺规则/缺证据）；Unresolved 必须 fail-closed，不能被偷偷映射成四级中的任意一项。

## 7. Unknown core / extensions / forward compatibility

继承 WBS-01：`closed core + explicit extension surface + fail-closed future core`。

#### Unknown canonical core
- unknown root/core field、unknown canonical enum/member semantics、unknown requiredness 均不得被旧 writer 静默忽略后保存。
- 当前 consumer 若不能完整理解 source canonical core，只允许：
  1. fail-closed；或
  2. raw-preserving / read-only inspection。
- read-only inspection 不授予 edit/save/release 权限。
- 不得因为“JSON parser 能解析”或 same MAJOR 就称为 Compatible。

#### `extensions`
- 未知但 namespaced 的 extension 可作为 opaque payload 保留；未知 extension 不进入 Effective/Release 业务语义。
- writer 若宣称可 round-trip，必须保留 extension key + payload 的数据语义，不得 drop、重命名、归一化成另一含义或复制进 canonical core。
- extension 有正式 schema 时按其 schema/version 校验；无 schema 时只能 opaque preserve。

#### Future schema
- source schemaVersion 高于 consumer 已声明支持范围时，默认禁止 writable open。
- 只有显式 support/compatibility rule 能解除该限制；不得推断“更高 MINOR 应该没问题”。

## 8. Compatibility Rule 与 deterministic assessment

每个可写 consumer 必须声明：
- 一个 **canonical write schemaVersion**；
- 一组 explicit readable/support rules；
- 可用 source→target migration paths；
- rule/version evidence。

确定性判定顺序固定（7 步）：
1. Parse normalized `schemaVersion`；无 canonical version 的 Legacy/Existing 进入受控 legacy classifier；
2. Resolve consumer canonical write version + declared support policy；
3. Lookup explicit source→target compatibility rule（default deny）；
4. Check unknown core / extension preservation capability；
5. Determine direct read/write vs migration requirement；
6. If migration required，resolve explicit migration path；
7. Produce Compatibility Outcome + rule/evidence；证据不足则 D7 `Unresolved` / fail-closed。

禁止：
- string lexical compare；
- “same major = compatible”捷径；
- implicit latest/current schema；
- unknown field drop；
- silent default fill；
- silent downgrade；
- loader 一边读一边隐式改写并覆盖原工程。

## 9. Upgrade / downgrade / migration decision

- source == canonical write version 且 rule Compatible → direct edit/save。
- older same-major source → 只有显式 rule 证明无需迁移时才 Compatible；否则 Migration Required/Breaking/Unsupported。
- newer source → 默认 read-only/fail-closed；不得用旧 writer 覆盖。存在显式无损 downgrade migration path 时可受控迁移，但仍不是 direct Compatible。
- MAJOR mismatch → direct Compatible = 0；必须显式迁移或阻断。
- pre-canonical Existing / LegacyProjectV0 → 只能经受控 legacy conversion/migration 进入首个 canonical `1.0.0`；不得给旧文件补一个猜测版本后直接当 canonical。

Migration Required 只做**判定与 handoff**；具体 plan/execution interface 交 TD-04 WBS-04。

## 10. Migration 与 WBS-04 atomic-save 的衔接

任何 schema migration 必须：
1. 保留原 committed engineering revision 不变；
2. 在独立 candidate/workspace 形成 target-schema ProjectDocument；
3. 完成 migration + target schema validation + 必需语义校验；
4. 作为新的 engineering revision 通过 WBS-04 atomic save 一次提交；
5. 失败/取消/OutcomeUnknown 不得把半迁移 candidate 作为 committed head；
6. migration result / rule / source-target version 必须可追踪，具体 migration execution fact owner 交 TD-04。

不得原地重写历史 revision 的 `schemaVersion` 或内容。

## 11. Product Version / JSON Schema dialect / RuntimePackage 边界

- Huayan Product Version 与 ProjectDocument schemaVersion 独立演进；产品发版不自动 bump schemaVersion，schemaVersion 变化也不推导产品版本。
- 每个产品/tool 版本必须声明其 readable schema support policy 与 exactly one canonical write schemaVersion。
- 同一产品版本可以读取多个 source schema，但普通 edit/save 目标必须规范化到其 canonical write schemaVersion（若需 migration，先迁移）。
- JSON Schema `$schema`（draft-04 / 2020-12 等）只是 validator/meta-schema dialect；改变 dialect 不等于 ProjectDocument schema MAJOR/MINOR/PATCH 变化，反之亦然。
- engineering revision 与 schemaVersion 正交：同一 schemaVersion 下可以有任意多个 engineering revisions。
- RuntimePackage/version 与 ProjectDocument schemaVersion 正交；发布链记录固定 ProjectDocument revision/source schema 追踪，但 Runtime 不直接加载 ProjectDocument。

## 12. Effective / Release Gate

进入 Effective/Release 前必须：
- Compatibility Assessment 已有确定 outcome；
- outcome 不得为 BREAKING / UNSUPPORTED / D7 Unresolved；
- MIGRATION_REQUIRED 必须先完成 migration，形成目标 canonical schema 的新 committed revision；
- unknown canonical core = 0；
- required extension semantics 若影响发布，必须有正式 extension schema/support；
- target canonical schema validation 通过；
- schema compatibility rule / migration evidence 可追踪。

## 13. Current → Target（latest main）

| # | Current | Target |
|---|---|---|
| M1 | canonical machine schema 无 root `schemaVersion` | WBS-01 target root required SchemaVersion + WBS-05 version semantics |
| M2 | current canonical `$schema`=draft-04 | JSON Schema dialect 与 ProjectDocument schemaVersion 分离 |
| M3 | legacy `project.schema.json` 有自由 string schemaVersion | legacy classifier/input only，不成为 canonical authority |
| M4 | root 未设置 additionalProperties=false | closed core + explicit extension surface |
| M5 | manual deserializer unknown key → `skipValue()` | unknown core fail-closed/read-only；不得 writable drop |
| M6 | serializer 只输出 known fields | round-trip 必须证明 preserve，否则禁止 writable forward-open |
| M7 | 无 MAJOR/MINOR/PATCH compatibility semantics | §4 固定增量规则 |
| M8 | 无 explicit reader/writer support matrix | consumer support policy + canonical write version |
| M9 | 无 deterministic source→target compatibility registry | explicit rule + default deny |
| M10 | 无 schema migration dispatch | Migration Required handoff TD-04 WBS-04 |
| M11 | 无 downgrade/future-writer policy | future write fail-closed；downgrade only explicit path |
| M12 | current save path 无 schema-aware migration atomicity | migration candidate → WBS-04 atomic committed revision |
| M13 | product/schema/dialect/runtime version boundary未机器化 | 四类版本正交 + trace declaration |
| M14 | 无 compatibility rule/version evidence | assessment 必须记录 rule/evidence |

## 14. Existing Gap Ledger（固定至少 14）

- G05-SCH-01 canonical machine schema 缺 root schemaVersion；
- G05-SCH-02 ProjectDocument schemaVersion 与 JSON Schema dialect 尚未机器区分；
- G05-SCH-03 MAJOR/MINOR/PATCH 兼容语义缺失；
- G05-SCH-04 首个 canonical schema version / pre-canonical classification 未落地；
- G05-SCH-05 product version ↔ schema support/write version 声明缺失；
- G05-SCH-06 reader/write direction compatibility matrix 缺失；
- G05-SCH-07 root additionalProperties 未关闭，unknown core validator policy 不完整；
- G05-SCH-08 manual parser `skipValue()` 导致 unknown round-trip 丢失；
- G05-SCH-09 target `extensions` opaque preservation 尚未 machine landed；
- G05-SCH-10 deterministic compatibility rule registry / default-deny 缺失；
- G05-SCH-11 source→target migration dispatch 缺失；
- G05-SCH-12 downgrade / future-writer policy 缺失；
- G05-SCH-13 schema migration 与 WBS-04 atomic commit 未 machine 闭环；
- G05-SCH-14 compatibility rule/version/evidence 未形成 machine fact。

## 15. Mechanical Acceptance（固定集合）

必须证明：
- canonical SchemaVersion components = exactly 3：MAJOR/MINOR/PATCH；
- normalized numeric comparison = true；lexical comparison = 0；
- first canonical ProjectDocument schema version = `1.0.0`；
- `schemaVersion == productVersion` assumption = 0；
- `schemaVersion == engineering revision` assumption = 0；
- `schemaVersion == RuntimePackage version` assumption = 0；
- `schemaVersion == JSON Schema $schema dialect` assumption = 0；
- PATCH change requiring migration or changing persistence semantics = 0；
- MINOR invalidating a previously valid canonical document = 0；
- MAJOR mismatch direct Compatible = 0；
- ProjectDocument compatibility levels = exactly 4：Compatible / Migration Required / Breaking / Unsupported；
- D7 Unresolved silently mapped to Compatible = 0；
- compatibility inferred only from numeric version = 0；
- unknown canonical core writable-drop allowance = 0；
- unknown extension silent-drop allowance = 0；
- future unsupported schema writable-open allowance = 0；
- implicit downgrade = 0；
- legacy free-string schemaVersion treated as canonical authority = 0；
- schema migration in-place overwrite of historical committed revision = 0；
- successful schema migration committed revision delta = exactly 1；
- failed/cancelled migration changes committed head = 0；
- Effective/Release with pending Migration Required = 0；
- product release automatically forces schemaVersion bump = 0；
- Existing Gap Ledger >= 14；
- concrete ProjectDocument JSON/YAML instance in formal doc = 0；
- machine schema/code mutation = 0。

## 16. Explicit non-scope / Handoff

WBS-05 不定义/不实现：
- TD-04 Identity/version identity encoding；
- generic asset/model compatibility algorithm；
- Migration Plan / Execution 的统一接口与 DSL（TD-04 WBS-04）；
- 迁移器实现、legacy converter 代码；
- JSON Schema draft-04 → 2020-12 实际升级；
- machine `schemas/project-document.schema.json` 修改；
- C++ parser/writer 修改；
- ProjectDocument fixture/instance（WBS-06）；
- RuntimePackage schema/version 设计（TD-13）。

## 17. Owner Gate

**not-required**。本 Candidate 严格细化 WBS-01 已明确交给 WBS-05 的 schemaVersion/unknown-field 规则，并用 D7 已冻结的方向兼容/显式迁移原则消除 #1345 ↔ TD-04 接口环；没有改变产品语义、ProjectDocument 7-envelope、12-domain、reference/resource、save/recovery Authority。

若后续发现必须改变上述 effective Authority，才重新触发 Owner Gate。

## 18. 无实例红线（No-Instance Red Line）

继承 ADR-HY-008：不得包含完整或局部 ProjectDocument JSON/YAML instance、具体项目/页面/对象/点位/绑定/资源业务值。规范性伪 IDL、version token、status、rule name、Current machine signature 与约束常量允许。

---

## 相关文档与追踪

- 上位：TD03-WBS01-PROJECTDOCUMENT-TOP-SCHEMA、TD03-WBS02-ENGINEERING-CONTENT-DOMAINS、TD03-WBS03-REFERENCE-RESOURCE-ORGANIZATION、TD03-WBS04-SAVE-TRANSACTION-RECOVERY-CONTRACT
- Design Authority：#1345 comment `5354948406`（WBS-05 Design Candidate）
- TD-03/TD-04 接口：#1349 comment `5354949978`（WBS-03 跨工件版本）、#1351 comment `5354951065`（WBS-05 公共兼容框架）
- 关联：#1314（Epic）、#1315（Version/Migration TD）、#1350（TD-04 WBS-04 迁移接口）、ADR-HY-008、ADR-HY-009、Huayan模型体系设计#0.13

## 修订记录

| 版本 | 日期 | 修订人 | 说明 |
|---|---|---|---|
| 0.1 | 2026-08-20 | 架构负责人 | 按 #1345 comment 5354948406 冻结 SchemaVersion 语义、MAJOR/MINOR/PATCH、reader/writer 方向兼容、四级 Compatibility Outcome、unknown-core/extensions、7 步 deterministic assessment、migration 与 WBS-04 atomic-save 衔接、product/dialect/runtime 版本轴边界；按 #1349/#1351 interface notes 固定 TD-03/TD-04 边界 |
