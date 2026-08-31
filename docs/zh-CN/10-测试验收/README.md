---
doc_id: HY-DOC-CAT-10
title: 测试验收
locale: zh-CN
document_type: category-index
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-version-bound
document_revision: "1.1"
product_baseline: all
owner: qa-owner
reviewers: [requirements-owner, architecture-owner, security-compliance-owner, release-owner]
approver: project-owner
approved_on: 2026-08-31
effective_on: 2026-08-31
last_reviewed: 2026-08-31
review_due: 2027-01-29
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links: ["#932", "#992", "#1037"]
generated_from: null
---

# 测试验收

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-10 | 1.1 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 测试负责人 | 项目负责人 | 2026-08-31 | 2026-08-31 |
<!-- DOC-CONTROL:END -->

## 目的

提供 Huayan 验证、确认、系统测试、用户验收和 L0-L6 追踪的唯一中央入口。

## 适用范围

覆盖所有工作产品、发布候选、质量预算、系统场景、制品部署和验收证据。

## 目标读者

QA、产品、需求、架构、开发、发布、交付、运维、验收代表和项目负责人。

## 本类别内容

- [验证与确认策略](验证与确认策略.md)（已生效）
- [系统测试规格](系统测试规格.md)（已生效）
- [用户验收规格](用户验收规格.md)（已生效）
- [L0-L6追踪矩阵](L0-L6追踪矩阵.md)（已生效）

## 已生效 V1.1 版本级验收事实

- [V1.1 产品验收与行业样板基线](V1.1产品验收与行业样板基线.md)（已生效，适用基线 V1.1.0.0）：A1 煤矿 / A2 水务 / A3 港口三个完整商业样板、B1 移动资源 / B2 健康停机 / B3 质量偏差三个聚焦异质夹具、八层验收与全局 Exit Gates。

本文件是 V1.1 的**版本级产品验收**入口，语义来自 GitHub Issue `#2485`，其上溯 `#2457`–`#2474`、`#2475`、`#2482`、`#2484`、`#2486` 与 `#2439`。版本级验收不以单 Feature 测试通过替代；任何一个商业样板若需要改 Core 专门字段才能完成，或专业事实必须被复制进 Huayan 才能工作，按 `#2485` 判定为产品设计或实现失败。

## 约束与限制

本类别建立稳定方法，不宣称任何具体版本已通过；环境、阈值、用例、结果和残余风险必须进入版本 L6 证据。原始大体量日志保存在 CI/测试制品系统。V1.1 版本级验收的具体执行结果同样不属于本文档，需进入版本 L6 证据。

## 相关文档与追踪

- [需求规格](../03-需求规格/README.md)
- [版本发布](../11-版本发布/README.md)
- GitHub Issue #1037

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.1 | 2026-08-31 | 增加 V1.1 产品验收与行业样板基线入口（HY-VV-ACC-001）并说明版本级验收与 L6 证据的关系 | 测试负责人 | 项目负责人 |
| 1.0 | 2026-07-29 | 建立 C15 测试验收入口并关闭 P0-VV | 测试负责人 | 项目负责人 |
| 0.1 | 2026-07-28 | 建立测试验收类别入口 | 文档治理负责人 | 项目负责人 |
