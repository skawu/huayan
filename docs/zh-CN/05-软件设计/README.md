---
doc_id: HY-DOC-CAT-05
title: 软件设计
locale: zh-CN
document_type: category-index
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.6"
product_baseline: all
owner: software-design-owner
reviewers: [architecture-owner, requirements-owner, qa-owner]
approver: project-owner
approved_on: 2026-07-31
effective_on: 2026-07-31
last_reviewed: 2026-08-04
review_due: 2027-01-29
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links:
  - "#1209"
  - "#1214"
  - "#932"
  - "#948"
  - "#998"
  - "#1000"
  - "#1003"
  - "#1005"
  - "#1015"
  - "#1148"
generated_from: null
---

# 软件设计

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-05 | 1.6 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 软件设计负责人 | 项目负责人 | 2026-07-31 | 2026-08-04 |
<!-- DOC-CONTROL:END -->

## 目的

说明组件内部职责、状态、数据、契约、异常和可测试性，并提供业务逻辑引擎等跨组件软件设计的唯一入口。

## 适用范围

覆盖工程文档模型、模型资产、业务逻辑引擎、运行闭环、存储迁移、服务、Designer、Runtime、Adapter 和构建系统详细设计。

## 目标读者

架构师、开发工程师、测试工程师和维护者。

## 本类别内容

- [工程文档模型详细设计](工程文档模型详细设计.md)（已生效）
- [模型与资产详细设计](模型与资产详细设计.md)（已生效）
- [Designer 核心详细设计](Designer核心详细设计.md)（已生效）
- [Runtime 核心详细设计](Runtime核心详细设计.md)（已生效）
- [业务逻辑引擎详细设计](业务逻辑引擎详细设计.md)（已生效，目标设计基线）
- [Huayan 构建系统设计](构建系统设计.md)（已生效，目标设计基线）
- 软件设计总览、核心领域设计、服务详细设计及应用详细设计将在迁移任务中逐项登记。

## 业务逻辑引擎设计阅读顺序

1. 先读 [ADR-HY-011](../04-系统架构/ADR/ADR-HY-011-业务逻辑引擎定位与架构边界.md) 理解产品和架构边界。
2. 涉及模型语义时，以 [Huayan 模型体系设计](../04-系统架构/Huayan模型体系设计.md) 和 [ADR-HY-009](../04-系统架构/ADR/ADR-HY-009-模型体系总体设计基线.md) 为上位依据，不在业务逻辑引擎设计中重新定义模型。
3. 再读 [业务逻辑引擎详细设计](业务逻辑引擎详细设计.md) 理解设计期、发布、运行实例、执行轨迹、Action 协作和扩展语义。
4. ProjectDocument、资产、Designer 和 Runtime 的通用机制分别以四份已生效详细设计为准；专项设计只补充业务逻辑引擎差异，不建立平行实现。
5. 涉及 IEC 61499 或 4diac FORTE 时读取 [ADR-HY-010](../04-系统架构/ADR/ADR-HY-010-IEC61499控制扩展边界与4diacFORTE采用策略.md)。

## 事实源边界

- 业务逻辑引擎详细设计定义稳定软件责任和执行语义。
- 模型体系语义以已生效总体设计和 ADR-HY-009 为准。
- ProjectDocument 字段、业务逻辑 Schema、状态枚举和 API 以未来批准的机器契约为准。
- `runtime.engine` 的类、执行器、线程和存储实现以代码与测试为准。
- UI 布局、视觉和交互细节以体验设计和版本原型为准。
- 运行与故障的单次证据进入测试、日志、审计或 Issue，不进入本目录规范正文。

## 约束与限制

字段级契约必须引用 `schemas/`，不得在文档中维护第二份字段事实。《业务逻辑引擎详细设计》虽已生效，但其 `implementation_scope` 为 `target`；不得将目标设计表述为当前实现完成或版本交付事实。

## 相关文档与追踪

- [系统架构](../04-系统架构/README.md)
- [软件需求](../03-需求规格/软件需求.md)
- `schemas/`
- GitHub Issue #932
- GitHub Issue #948
- GitHub Issue #1148
- GitHub Issue #1209
- GitHub Issue #1214

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.6 | 2026-08-04 | 对齐业务逻辑引擎详细设计的已生效状态，并明确其仍为目标设计而非实现完成证据 | 软件设计负责人 | 项目负责人 |
| 1.5 | 2026-07-30 | 登记业务逻辑引擎详细设计及其事实源边界 | 软件设计负责人 | 项目负责人（已通过） |
| 1.4 | 2026-07-29 | 根据 D6-1 将构建系统设计登记为已生效目标基线 | 软件设计负责人 | 项目负责人 |
| 1.3 | 2026-07-29 | 登记 C11 Runtime 核心详细设计并关闭 P0-SWD | 软件设计负责人 | 项目负责人 |
| 1.2 | 2026-07-29 | 登记 C10 Designer 核心详细设计 | 软件设计负责人 | 项目负责人 |
| 1.1 | 2026-07-29 | 登记 C9 模型与资产详细设计 | 软件设计负责人 | 项目负责人 |
| 1.0 | 2026-07-29 | 建立 C8 工程文档模型详细设计入口 | 软件设计负责人 | 项目负责人 |
| 0.1 | 2026-07-28 | 建立软件设计类别入口 | 文档治理负责人 | 待审核 |
| 0.2 | 2026-07-29 | 登记构建系统设计 | 文档治理负责人 | 待审核 |
