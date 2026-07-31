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
document_revision: "1.3"
product_baseline: all
owner: architecture-owner
reviewers: [requirements-owner, software-design-owner, operations-owner, qa-owner]
approver: project-owner
approved_on: 2026-07-31
effective_on: 2026-07-31
last_reviewed: 2026-07-30
review_due: 2027-01-30
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links: ["#932", "#942", "#994", "#996", "#1149", "#1148"]
generated_from: null
---

# 系统架构

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-04 | 1.3 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-07-31 | 2026-07-30 |
<!-- DOC-CONTROL:END -->

## 目的

提供 Huayan 系统架构视图、模型体系基线、业务逻辑引擎边界和架构决策的唯一入口，说明系统如何在已批准边界内满足需求。

## 适用范围

覆盖上下文、逻辑、运行、数据、集成、部署、模型体系、模型驱动核心、业务逻辑引擎、Designer、Runtime 和服务架构。

## 目标读者

项目、产品、需求、架构、软件设计、开发、测试、安全、交付和运维人员。

## 架构视图

- [架构说明总览](架构说明总览.md)
- [系统上下文视图](系统上下文视图.md)
- [逻辑视图](逻辑视图.md)（业务逻辑引擎修订评审中）
- [运行视图](运行视图.md)
- [数据视图](数据视图.md)（业务逻辑引擎修订评审中）
- [集成视图](集成视图.md)
- [部署视图](部署视图.md)

## 模型体系与核心架构

- [Huayan 模型体系总体设计](Huayan模型体系总体设计.md)（已生效）
- [Huayan 模型体系设计思维导图](Huayan模型体系设计思维导图.md)（已生效）
- [Huayan 模型驱动核心架构](模型驱动核心架构.md)（业务逻辑引擎修订评审中）
- [Designer 架构](Designer架构.md)（业务逻辑引擎修订评审中）
- [Runtime 架构](Runtime架构.md)（业务逻辑引擎修订评审中）
- [服务能力、部署单元与成熟度目录](ADR/ADR-HY-007-服务能力与成熟度目录.md)

## 已生效架构决策

- [ADR-HY-005：C++20、Qt 6.8 与后台无 Qt 技术基线](ADR/ADR-HY-005-C++20与Qt技术基线.md)
- [ADR-HY-006：源码目录、复用代码与进程装配边界](ADR/ADR-HY-006-源码目录与进程边界.md)
- [ADR-HY-007：服务能力、部署单元与成熟度目录](ADR/ADR-HY-007-服务能力与成熟度目录.md)
- [ADR-HY-008：ProjectDocument 持久化契约与旧工程格式](ADR/ADR-HY-008-ProjectDocument持久化契约.md)
- [ADR-HY-009：采用 Huayan 模型体系 V1.1 作为总体设计基线](ADR/ADR-HY-009-模型体系总体设计基线.md)

## 评审中架构决策

- [ADR-HY-011：业务逻辑引擎定位与架构边界](ADR/ADR-HY-011-业务逻辑引擎定位与架构边界.md)
- [ADR-HY-010：IEC 61499 控制扩展边界与 4diac FORTE 采用策略](ADR/ADR-HY-010-IEC61499控制扩展边界与4diacFORTE采用策略.md)

ADR-HY-011 定义业务逻辑引擎的产品与架构位置，并明确其只使用 ADR-HY-009 已批准的模型体系语义；ADR-HY-010 独立处理旧 IEC 61499 路线和未来 4diac FORTE 控制扩展条件。

## 阅读规则

1. 先读总览和与任务相关的架构视图。
2. 涉及模型语义时，先读《Huayan 模型体系总体设计》和 ADR-HY-009，再读模型驱动核心与下位详细设计。
3. 涉及业务逻辑引擎时，先读 ADR-HY-011，再读模型驱动核心、Designer、Runtime、逻辑视图、数据视图和《业务逻辑引擎详细设计》。
4. 涉及 IEC 61499 或 4diac FORTE 时，再读 ADR-HY-010；不得用该路线替代业务逻辑引擎主线。
5. 字段级事实读取 Schema，构建事实读取 CMake，当前实现读取代码和测试。
6. `target`、`transition` 和 `candidate` 不得表述为当前已实现。
7. 评审中文档不覆盖 main 上的当前有效修订，只有批准并生效后才成为正式基线。
8. 旧架构目录只作为迁移输入，不得覆盖本入口、总体设计与 ADR。

## 约束与限制

本目录不得接收单服务类级设计、构建命令、操作手册、动态任务状态或具体 ProjectDocument 实例。思维导图只提供总体设计摘要，不得形成第二套模型语义；业务逻辑引擎详细软件语义位于软件设计目录，不在本入口复制。

## 相关文档与追踪

- [需求规格](../03-需求规格/README.md)
- [软件设计](../05-软件设计/README.md)
- [业务逻辑引擎详细设计](../05-软件设计/业务逻辑引擎详细设计.md)
- GitHub Issue #942、#994、#1149、#1148

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.3 | 2026-07-30 | 登记业务逻辑引擎与 IEC 61499 两项评审中 ADR，并保持模型体系 V1.1 架构入口 | 架构负责人 | 项目负责人（已通过） |
| 1.2 | 2026-07-30 | 登记 Huayan 模型体系总体设计、配套思维导图和 ADR-HY-009 | 架构负责人 | 项目负责人 |
| 1.1 | 2026-07-29 | 登记 C7 模型驱动核心、Designer、Runtime 与服务目录入口 | 架构负责人 | 项目负责人 |
| 1.0 | 2026-07-29 | 建立七项 C6 架构视图并收敛系统架构入口 | 架构负责人 | 项目负责人 |
| 0.2 | 2026-07-29 | 登记阶段 B 已生效 ADR 入口 | 架构负责人 | 项目负责人 |
| 0.1 | 2026-07-28 | 建立系统架构类别入口 | 文档治理负责人 | 待审核 |
