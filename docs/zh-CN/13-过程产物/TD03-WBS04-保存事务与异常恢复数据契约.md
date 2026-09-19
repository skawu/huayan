---
doc_id: TD03-WBS04-SAVE-TRANSACTION-RECOVERY-CONTRACT
title: TD-03 WBS-04 保存事务与异常恢复数据契约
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
last_reviewed: 2026-08-16
review_due: 2027-02-16
classification: internal
retention_class: product-lifecycle
source_doc_id: TD03-WBS03-REFERENCE-RESOURCE-ORGANIZATION
source_commit: null
supersedes: []
trace_links: ["#1314", "#1344", "#2184", "#1322", "#1391", "#1356", "ADR-HY-008", "ADR-HY-009", "TD03-WBS01-PROJECTDOCUMENT-TOP-SCHEMA", "TD03-WBS02-ENGINEERING-CONTENT-DOMAINS", "TD03-WBS03-REFERENCE-RESOURCE-ORGANIZATION", "Huayan模型体系设计#0.13"]
generated_from: TD03-WBS03-REFERENCE-RESOURCE-ORGANIZATION
---

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| TD03-WBS04-SAVE-TRANSACTION-RECOVERY-CONTRACT | 0.1 | 评审中 | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 |  | — | 2026-08-16 |
<!-- DOC-CONTROL:END -->


# TD-03 WBS-04 保存事务与异常恢复数据契约

## 目的

为 ProjectDocument 定义 backend-neutral 的保存事务（Save Transaction）与异常恢复（Recovery）逻辑数据契约，消除当前“固定 `.tmp + rename` + 先改内存再 flush”实现中的非确定性、内存>磁盘窗口与无确定性恢复问题，使每次成功保存形成 exactly one committed engineering revision head。

## 适用范围

TD-03 WBS-04 唯一正式设计交付物；适用 ProjectDocument 保存/恢复逻辑契约（logical atomicity）。不适用于 TD-11 物理 backend 实现与 TD-05 Designer 保存/恢复 UX 流程，亦不绑定具体存储选型。

## 目标读者

架构负责人、工程服务/Designer 实现者、TD-11 物理存储实现者、TD-05 UX 设计者、发布与运行时消费方。

## 约束与限制

- 仅定义逻辑契约，不冻结物理实现（temp/journal/WAL/DB/fsync/atomic replace）；
- 具体 Identity 编码交 TD-04，具体版本语法交 WBS-05；
- 不引入第 8 个 ProjectDocument root envelope，recovery metadata 不进入 `content/provenance`；
- 不承载任何具体 JSON/YAML instance 或存储布局示例（无实例红线）。

## 1. 范围（Scope）

本文件是 TD-03 WBS-04 的唯一正式设计交付物，定义 **ProjectDocument 的保存事务（Save Transaction）与异常恢复（Recovery）逻辑数据契约**。

本 WBS 负责 **logical atomicity**：transaction contract、committed head、candidate/base revision、revision commit、commit point、SaveResult / OutcomeUnknown、recovery evidence、deterministic recovery、backend-neutral invariants。

**非范围（本 AT 不定义）：**
- TD-11 负责 **physical atomicity implementation**：actual temp/journal/WAL/directory layout、flush/fsync/atomic replace/database transaction、cache/disk-space/storage-engine recovery implementation。
- TD-05 WBS-05 消费本契约定义 Designer 校验/保存/恢复 UX；不得重新定义 committed-head truth。
- 具体 `.tmp` 命名、OS syscall、SQLite/WAL、数据库或存储选型。

## 2. 接口边界（TD-03 / TD-11，固定）

依据 #1391 comment `5303587374`：
- WBS-04 只描述 **backend-neutral 逻辑契约**：stage → durable → atomic publish 的逻辑阶段与语义不变量；
- WBS-04 不得冻结 file backend 的 `.tmp` 命名、目录、OS syscall、SQLite/WAL 或数据库选型；
- file backend 可映射为 durable staging + atomic replace/head switch；DB/log backend 可映射为 transaction/append + conditional head update；具体物理实现交 TD-11；
- operational journal 生命周期（运行控制 journal）≠ 工程 revision 生命周期。

## 3. Authority Lineage（正文必须显式）

1. WBS-01 冻结 root `revision` 是 current revision identity/sequence、parent/source trace、actor/time/change provenance 的唯一入口，并把 revision ID/sequence 起点/parent/journal/atomic-save/recovery metadata 交 WBS-04；
2. WBS-02 冻结 revision/save journal 不进入 `content/provenance`；
3. WBS-03 冻结 references/resources/integrity，revision/save/recovery 为本 WBS handoff；
4. 模型 0.13 §15.1：每次保存形成可追踪修订，至少关联父修订、创建时间/主体、变更摘要、引用版本、校验状态、来源/迁移、发布关系；
5. ADR-HY-008：Designer/工程服务围绕同一 ProjectDocument 与工程修订协作；发布只读取固定、已验证工程修订；
6. #1344 comment `5303586742` 是本 WBS Design Authority；#1391 comment `5303587374` 只冻结 TD-03/TD-11 接口分工。

## 4. Core Invariant：Committed Head

每个 Project Identity 在任一时刻必须有 **exactly one authoritative committed engineering revision head**。

- staging/candidate 不得在 commit point 前对普通 reader 可见为 current revision；
- pre-commit 失败/abort 不得改变 committed head；
- save 成功不得早于 durable commit evidence；
- crash/restart 不得通过 mtime、路径、文件名、目录顺序或“看起来更新”猜 current revision；
- recovery control metadata 是持久化运行控制事实，不是 ProjectDocument `content/provenance`，不得形成第二工程事实源。

## 5. `RevisionEnvelope`（必须严格编码，WBS-04 细化）

```text
RevisionEnvelope
├── revisionId       : RevisionRef
├── sequence         : RevisionSequence
├── parentRevision?  : RevisionRef
├── sourceRevision?  : RevisionRef
├── committedAt      : Timestamp
├── committedBy      : ActorRef
└── changeSummary    : string
```

固定规则：
1. `revisionId/RevisionRef/ActorRef` 仅为抽象引用；具体 Identity 编码仍服从 TD-04。
2. initial committed engineering revision：`sequence = 0`，`parentRevision = Absent`。
3. 每次**成功保存**形成 exactly one 新 committed revision；后续 `sequence = committed base sequence + 1`。
4. `parentRevision` exactly 指向该事务 `expectedBaseRevision`；stale base 不得覆盖新 head。
5. copy/import 的来源关系使用 `sourceRevision`，不得冒充同工程 parent 链。
6. actor/time/changeSummary 归 root `revision`；不得继续以 metadata/revisions[] 双写形成第二事实源。
7. 同一 committed ProjectDocument 内的 `references` / `validation` 已天然属于该 revision snapshot；revision 不复制它们。
8. Release Candidate/Baseline/RuntimePackage 只引用固定工程 revision，不进入 revision lifecycle/state。

## 6. `ProjectSaveTransaction` 逻辑契约

```text
ProjectSaveTransaction
├── transactionRef       : SaveTransactionRef
├── projectIdentity      : IdentityRef
├── expectedBaseRevision : RevisionRef
├── candidateRevision    : RevisionRef
├── candidateSequence    : RevisionSequence
├── candidateDigest      : ContentDigest
└── phase                : SaveTransactionPhase

SaveTransactionPhase = PREPARING | STAGED | COMMITTED | ABORTED | RECOVERY_REQUIRED
```

`transactionRef`、stage locator、journal record 等用于事务/恢复相关性，不是工程语义身份，不得成为新的 ProjectDocument root envelope。

**Initial create** 使用同一提交语义：base/parent absent，candidate sequence=0；不另发明第二套“创建持久化协议”。

## 7. 保存准入与 Draft 边界

保存不是 Effective/Release Gate。Save admission 只要求：
- Project identity 与 expected base 一致；
- candidate 可按当前受支持 persistence contract 序列化/结构校验；
- transaction closure 中已声明必须参与本次提交的资源/完整性证据可被一致 staged；
- 不存在 stale-base conflict。

Draft 中由 WBS-03 允许的显式 unresolved/optional/reference 中间态可以被保存；不得为了持久化而强迫 Draft 满足 Effective/Release 完整性。

## 8. 固定 8 步 Atomic Save Protocol

所有 backend 必须语义等价满足：

1. **Read/Bind Base**：读取 authoritative committed head，绑定 `expectedBaseRevision`；不匹配 => `Conflict`，零修改。
2. **Build Candidate**：形成 candidate revision（parent=base，sequence=base+1；initial create=0），计算 candidate digest。
3. **Validate Candidate**：做 persistence/transaction consistency 检查，不把 Effective completeness 当 save gate。
4. **Stage Isolated**：candidate 与本事务声明的 project-owned resource mutations 进入不可作为 current head 可见的隔离 staging。
5. **Durability Barrier (Stage)**：stage + 最小 recovery record 达到 backend 声明的 durable prepared 状态；失败仍保留 base authority。
6. **Conditional Commit / Commit Point**：再次确认 head==expected base，并以 backend 原子原语将 candidate 发布为唯一 committed head；这是唯一 commit point。
7. **Durability Barrier (Commit)**：使 committed head + commit evidence 达到重启后可确定恢复的持久状态。
8. **Finalize/Acknowledge**：记录/确认 commit evidence，清理可安全删除的 staging；只有完成第 7 步后才能向 caller 返回 `Committed`。清理失败不得把已 durable committed 的事务伪装为未提交。

file backend 可映射为 durable staging + atomic replace/head switch；DB/log backend 可映射为 transaction/append + conditional head update。具体物理实现交 TD-11。

## 9. Save Result / Failure Contract

```text
SaveResult.status = Committed | Conflict | Aborted | OutcomeUnknown | RecoveryRequired
```

最小 reason 必须覆盖：
- `base-revision-conflict`
- `persistence-validation-failed`
- `permission-denied`
- `no-space`
- `stage-write-failed`
- `integrity-failed`
- `commit-failed`
- `durability-failed`
- `recovery-evidence-invalid`

语义：
- commit point 前确定失败 => `Aborted`（或 `Conflict`），base head 不变；
- 如果 failure/crash 发生在“可能已到 commit point、但 caller 尚无 durable 可判定结果”的窗口 => caller 只能得到/恢复为 `OutcomeUnknown`，**不得直接重试生成新 revision**；
- restart/retry 必须先按同一 transactionRef/candidateRevision 对账；
- durable commit evidence 已成立时，即使 ACK/cleanup 失败，恢复结论仍是 `Committed`；
- 无法判定 commit truth => `RecoveryRequired`，fail-closed。

## 10. 最小 Recovery Record（storage-side operational evidence）

```text
SaveRecoveryRecord
├── transactionRef
├── projectIdentity
├── expectedBaseRevision
├── candidateRevision
├── candidateSequence
├── candidateDigest
├── stageRef             # backend-local opaque locator
└── phase/evidence
```

该记录：
- 不进入 `content` / `provenance`；
- 不新增第 8 个 ProjectDocument root envelope；
- `stageRef` 不是 identity；
- 由 TD-11 决定是 sidecar、journal、WAL record、DB row 还是 log record。

## 11. Recovery Decision Contract

| 可验证事实 | 恢复结论 |
|---|---|
| committed base 有效；candidate 仅 staged；无 commit evidence | base 保持 head；candidate 为 orphan/stage，可受控清理/隔离，绝不自动提升 |
| durable commit evidence 指向 candidate，candidate digest/closure 有效 | candidate = committed head；即使原 caller 未收到成功，也返回/对账为 Committed |
| committed head 已是同一 transaction/candidate | idempotent success；不得再生成第二 revision |
| commit evidence 指向 candidate，但 candidate 缺失/损坏/校验失败 | RecoveryRequired；不得静默回退并伪装正常保存成功 |
| evidence 冲突、head/base/candidate 无法唯一判定 | RecoveryRequired；fail-closed |
| 仅发现 stale temp/stage，无法证明 commit | 不得按 mtime/name/path 推断；不成为 head |

显式“恢复到上一已验证 committed revision”可以由恢复流程执行，但必须产生明确 Recovery 结果/诊断；不得在普通 load 中静默 fallback 后声称 candidate 已成功保存。

## 12. Revision Commit / Retry 规则

- successful transaction → exactly one committed revision；
- aborted transaction → committed revision count delta = 0；
- stale-base transaction → committed revision count delta = 0；
- OutcomeUnknown 重试必须以 transactionRef + candidate identity/digest 对账，idempotent；不得 duplicate revision；
- base/head CAS 是逻辑契约，不得仅依赖单进程 mutex；TD-11 必须映射到其 backend 的条件提交能力；
- revision committedAt 以 commit 成立时点为语义，不等同 transaction startedAt；
- operational journal 生命周期不等于 engineering revision 生命周期。

## 13. Transaction Boundary

WBS-04 的原子保存边界只覆盖：
- candidate ProjectDocument committed revision；
- 与该 candidate 同一 save closure 中、若未同步提交会造成 ProjectDocument 自相矛盾的 project-owned resource mutation / integrity evidence。

不自动纳入：
- 独立 Validation Run 历史；
- ProjectSnapshot；
- Release Candidate / Release Baseline；
- RuntimeSnapshot / RuntimePackage；
- runtime facts/history；
- workspace/undo/selection sidecar。

这些对象各自有独立事实与事务边界。

## 14. Current → Target 机器事实映射（严格回到 #1344 evidence）

| # | Current machine fact | WBS-04 Target |
|---|---|---|
| M1 | `atomicWrite`：固定 `.tmp` + `rename` | backend-neutral isolated stage + unique commit point + durable commit evidence |
| M2 | write/close 后直接 rename，无统一 durability barrier contract | stage/commit 两级 durability semantics；物理 flush/fsync 交 TD-11 |
| M3 | `loadFromDisk()` 只读 `project.json`，无 staged/journal reconciliation | deterministic Recovery Decision Contract |
| M4 | `saveProjectModel(baseRevision)` 已做 optimistic conflict | 升格为所有 save transaction 的 expected-base conditional commit invariant |
| M5 | `saveProjectModel()` 先改内存 revision/model 再 flush | committed in-memory view 只在 commit 成立后切换；pre-commit failure 保持 base |
| M6 | `updateAndFlush()` 先写 `m_projects` 再 flush | 同上，消除 memory > disk 窗口 |
| M7 | root Existing `revisionNumber + revisions[] + preChangeRevision` | WBS-01 target `revision` envelope + WBS-04 RevisionEnvelope semantics |
| M8 | current initial revision=0 | target initial committed sequence=0；后续 successful save = base+1 |
| M9 | 无 transactionRef/candidateDigest/commit evidence/idempotent retry | SaveRecoveryRecord + OutcomeUnknown reconciliation |
| M10 | 无 no-space/permission/durability/recovery structured result | SaveResult + reason contract |
| M11 | file-system ProjectRepository 是当前实现 | target contract storage-backend-neutral；TD-11 决定 file/DB/log mapping |
| M12 | validation/snapshot 有独立文件/接口 | 明确不被自动并入 ProjectDocument save transaction |

## 15. Existing Gap Ledger（严格 #1344 语义，>=12）

- G04-TXN-01：固定 `.tmp + rename` 是实现技巧，尚无统一 logical commit contract。
- G04-TXN-02：无 stage durability / commit durability 双 barrier 语义。
- G04-TXN-03：无 transaction correlation / recovery record / commit evidence。
- G04-TXN-04：`loadFromDisk` 不识别 incomplete save，不做 deterministic recovery。
- G04-TXN-05：`saveProjectModel` 先修改 memory，再 flush，失败可 memory > disk。
- G04-TXN-06：`saveProjectDocument` / `updateAndFlush` 同样存在 memory-before-flush inconsistency（in-memory view 先于 durable commit）。
- G04-TXN-07：optimistic base check 仅覆盖 `saveProjectModel`，不是统一 save contract（其它保存入口无 base 绑定）。
- G04-TXN-08：OutcomeUnknown 缺 idempotent reconciliation，存在 duplicate revision 风险（崩溃后盲目重试生成第二 revision）。
- G04-TXN-09：缺 permission / no-space / write-failed / durability-failed / integrity-failed structured failure semantics。
- G04-TXN-10：Existing `revisionNumber/revisions[]` 尚未收敛到 WBS-01 target `revision` envelope。
- G04-TXN-11：当前实现强绑定 filesystem shape，缺 backend-neutral transaction capability contract。
- G04-TXN-12：缺可供 TD-18 PoC-1 直接使用的 crash-point / recovery mechanical oracle（可机械判定的崩溃点恢复判据）。

（以上为 Existing debt 清单，不是本 WBS 的 Target allowance；Target 由 §5~§13 冻结契约与 §16 Mechanical Acceptance 定义。）

## 16. Mechanical Acceptance（机器可验收，严格恢复 #1344 固定全集）

- authoritative committed head / Project Identity = exactly 1；
- initial committed revision sequence = 0；
- successful save committed revision delta = exactly 1；
- aborted / conflict save committed revision delta = 0；
- candidate visible as committed before commit point = 0；
- success returned before durable commit evidence = 0；
- pre-commit failure mutates committed head = 0；
- stale-base overwrite allowance = 0；
- OutcomeUnknown blind retry allowance = 0；
- same transaction retry duplicate revision = 0；
- orphan stage promoted without commit evidence = 0；
- mtime / path / temp filename used as commit truth = 0；
- recovery operational metadata stored in ProjectDocument `content/provenance` = 0；
- WBS-04 introduced ProjectDocument root sibling = 0；
- Draft save requiring Effective / Release completeness = 0；
- Release / Runtime / workspace facts inside save transaction = 0；
- concrete filesystem / OS / database API frozen by WBS-04 = 0；
- Existing Gap Ledger >= 12；
- concrete ProjectDocument JSON / YAML instance in formal doc = 0；
- machine schema / code mutation = 0。

## 17. Explicit non-scope

- 不冻结 TD-11 物理 backend 实现（temp/journal/WAL/DB/目录/fsync/atomic replace）；
- 不冻结 TD-05 Designer 保存/恢复 UX 流程；
- 不定义具体存储选型（SQLite/WAL/文件/数据库）；
- 不重新定义 committed-head truth（TD-05 消费本契约）。

## 18. 无实例红线（No-Instance Red Line）

本文为正式设计契约，**不得**包含任何具体 ProjectDocument JSON/YAML instance、具体 `.tmp` 文件名、具体 OS syscall、具体 SQLite/WAL/数据库语句或具体存储布局示例。所有伪 IDL 为冻结抽象结构（field/type 名称交 TD-04/WBS-05），不承载具体实例数据。

---

## 相关文档与追踪

- 上位：TD03-WBS01-PROJECTDOCUMENT-TOP-SCHEMA、TD03-WBS02-ENGINEERING-CONTENT-DOMAINS、TD03-WBS03-REFERENCE-RESOURCE-ORGANIZATION
- Design Authority：#1344 comment `5303586742`（WBS-04 Design Candidate）
- 接口边界：#1391 comment `5303587374`（TD-03/TD-11 分工）
- 关联：#1314（Epic）、#1322、#1356、ADR-HY-008、ADR-HY-009、Huayan模型体系设计#0.13 §15.1
- 下游实现分工：TD-11（physical atomicity）、TD-05 WBS-05（Designer 保存/恢复 UX）

## 修订记录

| 版本 | 日期 | 修订人 | 说明 |
|---|---|---|---|
| 0.1 | 2026-08-16 | 架构负责人 | 按 #1344 comment 5303586742 冻结 Committed Head 不变量、RevisionEnvelope/ProjectSaveTransaction/8 步 Atomic Save Protocol/SaveResult/Recovery Record/Recovery Decision Contract/Transaction Boundary；按 #1391 comment 5303587374 固定 TD-03/TD-11 接口边界 |
