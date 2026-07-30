---
doc_id: HY-DOC-CAT-09
title: 部署运维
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
owner: operations-owner
reviewers: [architecture-owner, security-compliance-owner, release-owner, qa-owner]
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
trace_links: ["#932", "#994", "#1028"]
generated_from: null
---

# 部署运维

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-09 | 1.0 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 部署运维负责人 | 项目负责人 | 2026-07-29 | 2026-07-29 |
<!-- DOC-CONTROL:END -->

## 目的

提供 Huayan 安装、配置、运行、升级、回滚和诊断的唯一中央入口，并区分稳定流程与版本绑定部署事实。

## 适用范围

覆盖 Designer、Runtime、目标服务、发布制品、工程/资产包、外部依赖和客户环境中的部署运维活动。

## 目标读者

发布、交付、运维、系统管理员、技术支持、安全和测试人员。

## 本类别内容

- [部署运维总览](部署运维总览.md)（已生效）
- [安装与离线部署指南](安装与离线部署指南.md)（已生效）
- [配置管理指南](配置管理指南.md)（已生效）
- [升级与回滚指南](升级与回滚指南.md)（已生效）
- [故障诊断指南](故障诊断指南.md)（已生效）
- [部署视图](../04-系统架构/部署视图.md)规定稳定部署边界。

## 阅读顺序

先用部署总览确定边界和版本输入，再按安装、配置、升级回滚和故障诊断进入具体活动。现场命令和数值必须来自对应版本的已验证部署资产。

## 约束与限制

本类别不批准默认拓扑、平台、端口、数据库、节点、资源、服务管理器、HA/DR 或支持 SLA。客户现场 IP、账号、密钥、工程实例和专有拓扑不得进入通用仓库。

## 相关文档与追踪

- [系统架构](../04-系统架构/README.md)
- [安全合规](../08-安全合规/README.md)
- [版本发布](../11-版本发布/README.md)
- GitHub Issue #1028

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-07-29 | 建立 C14 部署运维入口并关闭 P0-OPS | 部署运维负责人 | 项目负责人 |
| 0.1 | 2026-07-28 | 建立部署运维类别入口 | 文档治理负责人 | 项目负责人 |
