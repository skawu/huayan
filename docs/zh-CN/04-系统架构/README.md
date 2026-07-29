---
doc_id: HY-DOC-CAT-04
title: 系统架构
locale: zh-CN
document_type: category-index
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.1"
product_baseline: all
owner: architecture-owner
reviewers: [requirements-owner, software-design-owner, operations-owner, qa-owner]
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
trace_links: ["#932", "#942", "#994", "#996"]
generated_from: null
---

# 系统架构

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-04 | 1.1 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-07-29 | 2026-07-29 |
<!-- DOC-CONTROL:END -->

## 目的

提供 Huayan 系统架构视图和已生效架构决策的唯一入口，说明系统如何在已批准边界内满足需求。

## 适用范围

覆盖上下文、逻辑、运行、数据、集成、部署、模型驱动核心、Designer、Runtime 和服务架构。

## 目标读者

项目、需求、架构、软件设计、开发、测试、安全、交付和运维人员。

## 已生效架构视图

- [架构说明总览](架构说明总览.md)
- [系统上下文视图](系统上下文视图.md)
- [逻辑视图](逻辑视图.md)
- [运行视图](运行视图.md)
- [数据视图](数据视图.md)
- [集成视图](集成视图.md)
- [部署视图](部署视图.md)

## 已生效核心与子系统架构

- [模型驱动核心架构](模型驱动核心架构.md)
- [Designer 架构](Designer架构.md)
- [Runtime 架构](Runtime架构.md)
- [服务能力、部署单元与成熟度目录](ADR/ADR-HY-007-服务能力与成熟度目录.md)

## 已生效架构决策

- [ADR-HY-005：C++20、Qt 6.8 与后台无 Qt 技术基线](ADR/ADR-HY-005-C++20与Qt技术基线.md)
- [ADR-HY-006：源码目录、复用代码与进程装配边界](ADR/ADR-HY-006-源码目录与进程边界.md)
- [ADR-HY-007：服务能力、部署单元与成熟度目录](ADR/ADR-HY-007-服务能力与成熟度目录.md)
- [ADR-HY-008：ProjectDocument 持久化契约与旧工程格式](ADR/ADR-HY-008-ProjectDocument持久化契约.md)

## 阅读规则

1. 先读总览和与任务相关的视图，再读对应 ADR。
2. 字段级事实读取 schemas，构建事实读取 CMake，当前实现读取代码和测试。
3. `target`、`transition` 和 `candidate` 不得表述为当前已实现。
4. 旧架构目录只作为迁移输入，不得覆盖本入口与 ADR。

## 约束与限制

本目录不得接收单服务类级设计、构建命令、操作手册、动态任务状态或具体 ProjectDocument 实例。

## 相关文档与追踪

- [需求规格](../03-需求规格/README.md)
- [软件设计](../05-软件设计/README.md)
- GitHub Issue #942、#994

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.1 | 2026-07-29 | 登记 C7 模型驱动核心、Designer、Runtime 与服务目录入口 | 架构负责人 | 项目负责人 |
| 1.0 | 2026-07-29 | 建立七项 C6 架构视图并收敛系统架构入口 | 架构负责人 | 项目负责人 |
| 0.2 | 2026-07-29 | 登记阶段 B 已生效 ADR 入口 | 架构负责人 | 项目负责人 |
| 0.1 | 2026-07-28 | 建立系统架构类别入口 | 文档治理负责人 | 待审核 |
