---
title: 工程模型 ProjectDocument 生命周期
doc_id: TD03-WBS01-工程模型ProjectDocument生命周期
locale: zh-CN
document_type: 设计规范
source_role: ai-agent
normative_level: 基线
generation_mode: ai-generated
lifecycle_code: draft
lifecycle: 草稿
implementation_scope: 架构文档
document_revision: v0.1
product_baseline: all
owner: architecture-owner
approver: architecture-owner
last_reviewed: 2026-08-15
review_due: 2026-11-15
classification: 内部
retention_class: 长期
source_issue: "2168"
source_atomic_task: "2168"
derivation:
  - ADR-HY-008-ProjectDocument持久化契约
  - ADR-HY-009-模型体系总体设计基线
  - Huayan模型体系设计#0.13
---

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| TD03-WBS01-工程模型ProjectDocument生命周期 | v0.1 | 草稿 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 架构负责人 | — | 2026-08-15 |
<!-- DOC-CONTROL:END -->

# 工程模型 ProjectDocument 生命周期

## 目的

本文规定 Huayan 工程中 **ProjectDocument** 这一模型实体的生命周期、状态含义、状态迁移、与上层机器事实（ADR-HY-008、ADR-HY-009、Huayan 模型体系设计#0.13）的边界，以及冻结设计事实的承载方式。本文是模型体系设计#0.13「模型生命周期」在 ProjectDocument 对象类型上的具体落地规范。

## 适用范围

- 适用对象：`ProjectDocument` 及其在该生命周期下的所有实例（无论由 Designer 创建还是 Runtime 引用）。
- 适用环节：`ProjectDocument` 的定义、编辑、评审、发布、废弃全过程。
- 不适用：发布链路（Release Candidate / Release Baseline / RuntimePackage Build / Deployment / Load / Admission / Activation 等），以及非 `ProjectDocument` 的模型对象类型。发布链路遵循模型体系设计#0.13 第 7.3 节，不属于本文范围。

## 目标读者

- 工程模型设计者与维护者
- Designer / Runtime 开发者
- 文档治理与配置管理角色
- 需要理解 `ProjectDocument` 状态语义的评审与审计人员

## 约束与限制

- 本文**只读承载**以下上位 Authority，不得改写、重定义或覆盖其语义：
  - `ADR-HY-008-ProjectDocument持久化契约`（已生效）
  - `ADR-HY-009-模型体系总体设计基线`（已生效，冻结设计基线）
  - `Huayan模型体系设计.md#0.13`（模型体系总体设计）
- 本文不得引入与 ADR-HY-009 冻结体验设计、冻结语义相冲突的内容。
- 本文的 `ProjectDocument` 状态映射必须与模型体系设计#0.13 第 7 节生命周期语义一致，不得自行创造新的对立状态集合。
- 本文为 `草稿（Draft）` 状态，在通过评审前仅承载问题与设计草案，不强制要求内容完整。

## 1. ProjectDocument 生命周期状态

`ProjectDocument` 遵循模型体系设计#0.13 第 7.1/7.2 节「版本化、不可原地改写」的定义/工程修订生命周期。本文以 **四态生命周期** 承载其工程修订语义：

```text
[初始] Draft
→ In-Review
→ Effective
→ Withdrawn [终结]
```

| 状态 | 含义 | 可改写性 | 引用约束 |
| --- | --- | --- | --- |
| `Draft` | 文档已建立但不完整，必须显示当前待解决问题 | 可编辑 | 不得作为有效工程基线被发布引用 |
| `In-Review` | 文档进入评审，内容冻结为评审版本 | 评审期内不可原地改写 | 评审中版本可被评审上下文引用，但不得进入发布 |
| `Effective` | 通过适用校验并批准生效的文档版本 | 不可原地改写（需新版本替代） | 可作为有效工程基线被引用 |
| `Withdrawn` | 文档被撤回、不再作为当前有效基线 | 不可改写 | 历史引用仍须可解析，新引用必须提示 |

## 2. 状态迁移与持久化约束

- 状态迁移须在机器事实（ADR-HY-008 定义的 `ProjectDocument` 持久化契约）中可追溯，迁移行为保留主体、时间、依据。
- `Effective` 状态一旦达成，**不得原地改写**；任何内容变更必须产生新的 `Draft → In-Review → Effective` 序列，旧 `Effective` 版本进入历史基线。
- `Withdrawn` 为终结态，但历史引用（含发布基线中的引用）仍须可解析，符合 ADR-HY-009 与模型体系设计#0.13 关于「历史引用可解析」的基线要求。
- `In-Review` 期间对评审版本的修改，须通过新 `Draft` 序列进行，不得在评审态内原地改写，以保障评审证据与批准依据一致。

## 3. 与模型体系设计#0.13 的映射

- 本文四态（Draft / In-Review / Effective / Withdrawn）是模型体系设计#0.13 第 7.1/7.2 节定义生命周期在 `ProjectDocument` 上的投影，不引入新的对立状态。
- 模型体系设计#0.13 第 7.3 节「发布与运行链路」（Effective Engineering Baseline → Release Candidate → …）**不属于** `ProjectDocument` 工程修订状态；`Release Candidate`、`Release Baseline`、`Released` 不属于本文生命周期，遵循独立发布事实与发布链路。
- `ProjectDocument` 的 `Effective` 版本可作为「工程有效基线」的输入进入发布链路，但二者是不同事实，不得互相替代（构建成功 ≠ 部署成功 ≠ 装载/接纳成功）。

## 4. 冻结设计事实承载

本文承载以下冻结/已生效事实，作为只读基线，不重新定义：

- **ADR-HY-008（已生效）**：`ProjectDocument` 的持久化契约、结构字段与不可原地改写约束。
- **ADR-HY-009（已生效）**：模型体系总体设计基线、冻结体验设计与冻结语义；本文不覆盖、不冲突。
- **Huayan 模型体系设计#0.13**：模型生命周期统一定义；本文四态映射须与其一致。

如后续发现本文与上述 Authority 存在表述歧义，以上位 Authority 为准并修订本文，不得反向修改上位事实。

## 相关文档与追踪

- 上位 Authority：
  - `docs/zh-CN/04-系统架构/ADR/ADR-HY-008-ProjectDocument持久化契约.md`
  - `docs/zh-CN/04-系统架构/ADR/ADR-HY-009-模型体系总体设计基线.md`
  - `docs/zh-CN/04-系统架构/Huayan模型体系设计.md#0.13`
- 派生源：`GitHub Issue #2168`（Atomic Task）
- 关联：`docs/zh-CN/04-系统架构/TD02-WBS05-架构依赖红线与自动检查方案.md`（同类架构文档范式）

## 修订记录

| 版本 | 日期 | 修订人 | 说明 |
| --- | --- | --- | --- |
| v0.1 | 2026-08-15 | 2168 AT | 初稿，依据 ADR-HY-008/009 与模型体系设计#0.13 建立 ProjectDocument 四态生命周期与冻结事实承载 |
