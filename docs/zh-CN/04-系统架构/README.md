---
doc_id: HY-DOC-CAT-04
title: 系统架构
locale: zh-CN
document_type: category-index
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: in-review
lifecycle: 评审中
implementation_scope: current-and-target
document_revision: "1.5"
product_baseline: all
owner: architecture-owner
reviewers: [requirements-owner, software-design-owner, operations-owner, qa-owner]
approver: project-owner
approved_on: null
effective_on: null
last_reviewed: 2026-08-01
review_due: 2027-02-01
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links: ["#932", "#942", "#994", "#996", "#1149", "#1148", "#1203"]
generated_from: null
---

# 系统架构

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-04 | 1.5 | 评审中 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | — | 2026-08-01 |
<!-- DOC-CONTROL:END -->

## 目的

提供 Huayan 系统架构视图、模型体系、Designer、Runtime、服务能力与架构决策的统一入口，说明系统如何在已批准产品和需求边界内组织设计。

## 适用范围

覆盖系统上下文、逻辑、运行、数据、集成、部署、模型体系、模型驱动核心、Designer、Runtime 和服务架构。

## 目标读者

项目、产品、需求、架构、软件设计、开发、测试、安全、交付和运维人员。

## 架构视图

- [架构说明总览](架构说明总览.md)
- [系统上下文视图](系统上下文视图.md)
- [逻辑视图](逻辑视图.md)
- [运行视图](运行视图.md)
- [数据视图](数据视图.md)
- [集成视图](集成视图.md)
- [部署视图](部署视图.md)

## 模型体系与核心架构

### 统一模型体系规范

- [Huayan 模型体系设计](Huayan模型体系设计.md)（0.12，评审中）
- [Huayan 模型体系设计思维导图](Huayan模型体系设计思维导图.md)（0.12，配套摘要）
- [Huayan 模型体系设计完整性内部复审报告](Huayan模型体系设计完整性审查报告.md)（0.10）

《Huayan 模型体系设计》采用“总体设计—详细设计”总分结构，覆盖公共基础、工业对象、工业应用、工程、资产、发布运行、校验迁移以及横切本体与语义知识模型。

该文档批准生效后，取代《Huayan 模型体系总体设计》和《Huayan 模型体系总体设计到详细设计落地总览》，成为模型语义的统一规范性人类事实源。在批准前，main 上既有已生效总体设计继续保持现行基线。

### 模型专题设计

- [Huayan 模型核心语义详细设计](Huayan模型核心语义详细设计.md)
- [Huayan 类型系统、单位与值语义详细设计](Huayan类型系统单位与值语义详细设计.md)
- [Huayan 对象结构、关系与组合详细设计](Huayan对象结构关系与组合详细设计.md)
- [Huayan 状态、命令与事件行为模型详细设计](Huayan状态命令与事件行为模型详细设计.md)
- [Huayan 能力体系详细设计](Huayan能力体系详细设计.md)
- [Huayan 工业应用模型详细设计](Huayan工业应用模型详细设计.md)
- [Huayan 约束、校验、版本与迁移详细设计](Huayan约束校验版本与迁移详细设计.md)
- [Huayan 模型技术域投影详细设计](Huayan模型技术域投影详细设计.md)
- [Huayan 模型机器契约、C++ 领域模型与编译器详细设计](Huayan模型机器契约C++领域模型与编译器详细设计.md)

专题设计用于提供更细粒度说明。统一正文批准生效后，专题设计不得形成与统一正文冲突的并列解释。

### 子系统架构

- [Huayan 模型驱动核心架构](模型驱动核心架构.md)
- [Designer 架构](Designer架构.md)
- [Runtime 架构](Runtime架构.md)
- [服务能力、部署单元与成熟度目录](ADR/ADR-HY-007-服务能力与成熟度目录.md)

## 已生效架构决策

- [ADR-HY-005：C++20、Qt 6.8 与后台无 Qt 技术基线](ADR/ADR-HY-005-C++20与Qt技术基线.md)
- [ADR-HY-006：源码目录、复用代码与进程装配边界](ADR/ADR-HY-006-源码目录与进程边界.md)
- [ADR-HY-007：服务能力、部署单元与成熟度目录](ADR/ADR-HY-007-服务能力与成熟度目录.md)
- [ADR-HY-008：ProjectDocument 持久化契约与旧工程格式](ADR/ADR-HY-008-ProjectDocument持久化契约.md)

## 评审中架构决策

- [ADR-HY-009：采用《Huayan 模型体系设计》作为统一模型基线](ADR/ADR-HY-009-模型体系总体设计基线.md)
- [ADR-HY-011：业务逻辑引擎定位与架构边界](ADR/ADR-HY-011-业务逻辑引擎定位与架构边界.md)
- [ADR-HY-010：IEC 61499 控制扩展边界与 4diac FORTE 采用策略](ADR/ADR-HY-010-IEC61499控制扩展边界与4diacFORTE采用策略.md)

## 阅读规则

1. 涉及模型语义时，先读《Huayan 模型体系设计》，再按主题读取对应专题详细设计。
2. 涉及行业概念、分类、语义映射和推断时，读取统一正文第 21 章；不得把本体或知识图谱提升为对象模型、工程模型或运行事实源。
3. 思维导图只提供摘要，发生歧义时服从《Huayan 模型体系设计》。
4. 字段级机器表示读取机器契约和 Schema，当前实现读取代码和测试；任何技术表示不得反向改变产品模型语义。
5. 涉及 Designer、Runtime 或服务边界时，读取对应架构文档，但不得把软件模块和部署结构混入模型语义。
6. 涉及业务逻辑执行边界时，读取 ADR-HY-011；涉及 IEC 61499 时读取 ADR-HY-010。
7. `target`、`transition` 和 `candidate` 不得表述为当前已实现。
8. 评审中文档不覆盖 main 上的当前有效修订，只有批准并生效后才成为正式基线。

## 约束与限制

本目录不得接收动态任务状态、开发计划、单服务类级设计、构建命令或具体工程实例。正式复审报告可以登记，但不得把讨论过程或临时整改清单写入规范正文。

## 相关文档与追踪

- [需求规格](../03-需求规格/README.md)
- [软件设计](../05-软件设计/README.md)
- [安全合规](../08-安全合规/README.md)
- [测试验收](../10-测试验收/README.md)
- GitHub Issue #942、#994、#1149、#1148、#1203

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.5 | 2026-08-01 | 登记《Huayan 模型体系设计》0.12、横切本体与语义知识模型和内部全量复审结果 | 架构负责人 | 评审中 |
| 1.4 | 2026-08-01 | 登记统一正文 0.11、思维导图和初步完整性审查 | 架构负责人 | 内部复审发现主文档详细语义压缩过度 |
| 1.3 | 2026-07-30 | 登记业务逻辑引擎与 IEC 61499 两项评审中 ADR，并保持模型体系 V1.1 架构入口 | 架构负责人 | 项目负责人 |
| 1.2 | 2026-07-30 | 登记 Huayan 模型体系总体设计、配套思维导图和 ADR-HY-009 | 架构负责人 | 项目负责人 |
| 1.1 | 2026-07-29 | 登记模型驱动核心、Designer、Runtime 与服务目录入口 | 架构负责人 | 项目负责人 |
| 1.0 | 2026-07-29 | 建立系统架构视图与入口 | 架构负责人 | 项目负责人 |
