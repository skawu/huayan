---
doc_id: HY-OD-002
title: Huayan产品总体设计与系统架构设计文档
locale: zh-CN
document_type: product-overall-design-and-system-architecture
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "2.1"
product_baseline: all
owner: architecture-owner
reviewers: [product-owner, software-design-owner, ux-owner, security-compliance-owner, qa-owner]
approver: project-owner
approved_on: 2026-08-06
effective_on: 2026-08-06
last_reviewed: 2026-08-06
review_due: 2027-02-06
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links: ["#1209", "#1223", "#1282"]
generated_from: null
---

# Huayan产品总体设计与系统架构设计文档

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-OD-002 | 2.1 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 批准/生效日期 | 最近复审 |
|---|---|---|---|
| 产品与架构负责人 | 项目负责人 | 2026-08-06 | 2026-08-06 |
<!-- DOC-CONTROL:END -->

## 目的

登记经项目负责人核准的《Huayan产品总体设计与系统架构设计文档》V2.1，建立其生命周期、批准证据、归档制品、完整性摘要和后续工作追踪入口。

## 适用范围

HY-OD-002 V2.1 统一描述 Huayan 的产品总体设计、系统架构、架构内核、能力引擎、Designer、Runtime、发布运行链、事实所有权、集成、部署、质量、安全与架构治理边界。

本文是正式登记与导航入口，不复制 DOCX 正文。专题语义仍由 `docs/manifest.yaml` 登记的产品、需求、模型、ADR、子系统架构、软件设计和机器事实源承担；发生冲突时按《事实源与基线管理规范》和 manifest 的主题权威关系处理。

## 核准结论

项目负责人于 2026-08-06 核准 HY-OD-002 V2.1。核准结论如下：

- 文档内容、结构、术语、图表、自动目录、自动编号、样式和最终渲染已完成回归审查；
- 文档状态由 `in-review` 转为 `effective`；
- 本修订从 2026-08-06 起作为 Huayan 产品总体设计与系统架构的已生效综合基线；
- 一般优化建议不再触发 HY-OD-002 改版；只有 Blocker、上位事实变更或项目负责人明确要求才允许重新打开总体设计。

## 归档制品与完整性

| 制品 | 文件名 | SHA-256 |
|---|---|---|
| 可编辑正式稿 | `HY-OD-002_Huayan产品总体设计与系统架构设计文档_正式稿_V2.1.docx` | `9e6f5e78fb6af55f6e2912971fcc04c44295a912d49bd846103a04d03dd85c9a` |
| 固化阅读稿 | `HY-OD-002_Huayan产品总体设计与系统架构设计文档_正式稿_V2.1.pdf` | `6232382166eb5485421f185c40993019023d8ed5c597eec3a74a6f56049f875d` |
| 正式归档包 | `HY-OD-002_Huayan产品总体设计与系统架构设计文档_V2.1_正式归档包_20260806.zip` | `ae93bddc86f8550b336a44295e26778acca3871b9b20f967b5cb162a3531d623` |

归档包包含 DOCX、PDF 和 `HY-OD-002_V2.1_SHA256SUMS.txt`。仓库登记页保存文件名与摘要；二进制制品进入受控归档空间，不在正文中复制为 Base64 或拆分片段。

## 权威边界

HY-OD-002 是综合总体设计基线，不取代以下专题权威：

- 产品定位、边界、角色和能力服从产品定义与正式需求；
- 模型语义服从《Huayan 模型体系设计》及 ADR-HY-009；
- ProjectDocument 服从 ADR-HY-008 和对应 Schema；
- 服务能力、部署单元与成熟度服从 ADR-HY-007；
- 业务逻辑引擎服从 ADR-HY-011；
- Kit 与内置资产服从 ADR-HY-012；
- 字段、接口、构建、部署和测试事实服从 manifest 登记的机器事实源。

HY-OD-002 不把架构内核、能力引擎、服务能力、部署单元、进程、微服务或代码模块解释为同一层概念。

## 后续工作

后续下位设计和实现工作统一由 GitHub Issue #1282 追踪，覆盖：

1. 架构内核与能力引擎 ADR 收口；
2. 内核—引擎—生命周期—事实域—部署单元映射；
3. Designer、Runtime 和各能力引擎详细设计；
4. 版本级容量与性能基线；
5. 旧工程转换失败闭环；
6. 文档、Schema、代码和测试的一致性回归。

动态计划、进度和评审证据只进入 Issue/PR，不回写本文形成讨论流水。

## 变更控制

下列变化必须重新进入项目负责人闸门：

- 产品定位或产品范围；
- 核心模型、Definition/Instance 或事实所有权；
- ProjectDocument 或发布运行链；
- Designer/Runtime 职责边界；
- 现场最终控制权与功能安全边界；
- 四类架构内核或六类能力引擎的上位语义。

普通详细设计、接口、测试和实现缺口不得反向修改 HY-OD-002。

## 相关文档与追踪

- [Huayan 产品定义](../02-产品定义/Huayan产品定义.md)
- [Huayan 模型体系设计](Huayan模型体系设计.md)
- [Designer 架构](Designer架构.md)
- [Runtime 架构](Runtime架构.md)
- [ADR-HY-007](ADR/ADR-HY-007-服务能力与成熟度目录.md)
- [ADR-HY-008](ADR/ADR-HY-008-ProjectDocument持久化契约.md)
- [ADR-HY-009](ADR/ADR-HY-009-模型体系总体设计基线.md)
- [ADR-HY-011](ADR/ADR-HY-011-业务逻辑引擎定位与架构边界.md)
- [ADR-HY-012](ADR/ADR-HY-012-Kit契约与内置资产唯一表示.md)
- GitHub Issue #1209、#1223、#1282

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 2.1 | 2026-08-06 | 完成总体架构重构后的评审收口、目录与格式修复、架构内核和能力引擎决策登记，形成项目负责人核准的正式生效版本 | Huayan 产品与架构组 | 项目负责人（已批准并生效） |
