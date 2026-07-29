---
doc_id: HY-DOC-CAT-03
title: 需求规格
locale: zh-CN
document_type: category-index
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.0"
product_baseline: all
owner: requirements-owner
reviewers:
  - product-owner
  - architecture-owner
  - qa-owner
  - security-compliance-owner
approver: project-owner
approved_on: 2026-07-29
effective_on: 2026-07-29
last_reviewed: 2026-07-29
review_due: 2027-01-29
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links:
  - "#991"
  - "#992"
generated_from: null
---

# 需求规格

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-03 | 1.0 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 需求负责人 | 项目负责人 | 2026-07-29 | 2026-07-29 |
<!-- DOC-CONTROL:END -->

## 目的

提供 Huayan P0 需求基线的唯一入口，以可验证要求说明利益相关方、系统和软件必须满足什么，并分离跨版本稳定需求与版本数值承诺。

## 适用范围

覆盖 Huayan 平台及 Designer、Runtime、工程资产、受控集成、质量与安全需求。

## 目标读者

产品、需求、架构、设计、开发、测试、安全、交付、运维和发布人员。

## 已生效需求事实

1. [利益相关方需求](利益相关方需求.md)（HY-REQ-STK-001）：L1 用户任务、价值和责任边界。
2. [系统需求](系统需求.md)（HY-REQ-SYS-001）：L2 系统行为、外部系统责任和运行边界。
3. [软件需求](软件需求.md)（HY-REQ-SW-001）：软件可承接行为、机器事实与接口边界。
4. [质量属性需求](质量属性需求.md)（HY-REQ-QUA-001）：强制预算项和版本数值批准机制。
5. [安全需求](安全需求.md)（HY-REQ-SEC-001）：身份、权限、完整性、审计和功能安全责任边界。

## 追踪模型

```text
L0 产品、角色、场景与业务事实
  → L1 HY-STK-* 利益相关方需求
  → L2 HY-SYS-* 系统需求
  → HY-SW-* / HY-QUA-* / HY-SEC-* 可实施与横切要求
  → L6 版本验证、验收与发布证据
```

| 状态 | 含义 | 发布约束 |
|---|---|---|
| current | 现有基线已有可复核证据 | 仍须由版本验收确认 |
| target | 已批准为必须满足的目标，尚不能视为已实现 | 未闭环不得宣称已交付 |
| version-bound | 数值、规模、平台或例外绑定具体版本 | 无批准预算和实测证据不得发布 |

需求 ID 一经发布不得改作其他含义；修改规范陈述必须评估上下游和版本影响。动态实现进度进入 Issue、PR、版本需求与 L6 证据，不写回长期需求正文。

## D5 已批准基线

- 稳定需求与版本需求分层。
- 本地优先、离线工程为基线；联机调试为受控目标能力。
- 跨版本文档只批准质量原则与强制预算项，不伪造统一数值。
- 安全、权限和审计进入需求，但 Huayan 不承担 PLC/DCS/SIS 的实时控制、联锁、保护或功能安全责任。

## 约束与限制

- 需求文档不得混入设计方案、实现步骤、动态任务状态或单次测试结果。
- 所有“必须/应”要求必须具有 ID、状态、上游来源、下游承接和验证方法。
- 不得将 `target` 写成 current，不得把目录、代码存在或演示结果直接等同于能力交付。
- ProjectDocument 字段级事实只存在于 Schema；正式文档不得包含具体工程实例。

## 相关文档与追踪

- [产品定义](../02-产品定义/README.md)
- [系统架构](../04-系统架构/README.md)
- [测试验收](../10-测试验收/README.md)
- GitHub Issue #991、#992

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-07-29 | 依据 D5-1～D5-4 建立五份 P0-REQ 唯一事实源和追踪入口 | 需求负责人 | 项目负责人 |
| 0.1 | 2026-07-28 | 建立需求规格类别入口 | 文档治理负责人 | 待审核 |
