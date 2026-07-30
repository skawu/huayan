---
doc_id: ADR-HY-009
title: 采用 Huayan 模型体系 V1.1 作为总体设计基线
locale: zh-CN
document_type: architecture-decision-record
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.0"
product_baseline: all
owner: architecture-owner
reviewers: [product-owner, requirements-owner, software-design-owner, qa-owner]
approver: project-owner
approved_on: 2026-07-30
effective_on: 2026-07-30
last_reviewed: 2026-07-30
review_due: 2027-01-30
classification: internal
retention_class: permanent-record
source_doc_id: null
source_commit: null
supersedes: []
trace_links: ["#1149"]
generated_from: null
---

# ADR-HY-009：采用 Huayan 模型体系 V1.1 作为总体设计基线

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| ADR-HY-009 | 1.0 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-07-30 | 2026-07-30 |
<!-- DOC-CONTROL:END -->

## 目的

记录采用《Huayan 模型体系总体设计》V1.1 作为 Huayan 模型语义上位基线的架构决策，防止工程文件、页面、协议、代码或运行实现反向定义产品模型内核。

## 适用范围

适用于后续模型详细设计、工程模型与持久化设计、模型与资产设计、Designer、Runtime、发布转换、Adapter、Schema、代码和测试。

## 目标读者

产品负责人、需求负责人、架构负责人、软件设计负责人、开发人员、测试人员和文档维护人员。

## 状态

本决策已生效。后续设计和实现必须遵循本决策；改变已冻结总体结构时，必须先修订本 ADR 和《Huayan 模型体系总体设计》。

## 背景

现有 Huayan 文档已经规定模型驱动核心、ProjectDocument 持久化契约、模型与资产、Designer 和 Runtime 的职责边界，但此前缺少一份专门回答“Huayan 使用什么语义描述工业对象和工业应用”的总体设计基线。

缺少该基线会导致以下风险：

- 以 ProjectDocument、页面、Tag、协议地址或代码类代替模型语义；
- 工业对象、应用编排、监测和运行事实之间边界不清；
- 属性、状态、命令和事件在不同组件中出现不同含义；
- 复用机制被模板、资产包或继承结构反向决定；
- Designer、Runtime 和外部标准形成多套不一致语义。

## 备选方案

### 继续由既有架构和软件设计文档分散描述模型语义

不采用。既有文档分别关注模型驱动核心、工程持久化、资产、Designer 和 Runtime，不能代替统一模型体系定义；继续分散维护会保留术语冲突和多事实源风险。

### 以 ProjectDocument 或持久化 Schema 作为模型体系本体

不采用。ProjectDocument 是工程持久化聚合，Schema 是机器持久化契约；二者不能反向决定工业对象、工业应用和能力语义，也不能承载全部设计期与运行投影。

### 直接以现有 C++ 类、页面结构或协议数据点作为模型体系

不采用。代码类、页面和协议是受控表示或外部映射，结构会随实现演进；将其提升为模型本体会造成实现耦合，并形成多套不一致语义。

### 采用独立的 Huayan 模型体系总体设计

采用。由规范性总体设计冻结模型语义，由工程、资产、Designer、Runtime、Schema、代码和测试分别承载受控投影与机器事实。

## 决策

采用《Huayan 模型体系总体设计》V1.1 作为模型体系总体设计基线，并冻结以下决策：

1. Huayan 模型体系由工业对象模型、工业应用模型以及模型组织与基础机制构成。
2. 工业对象由对象结构、对象属性、对象行为和对象约束构成。
3. 状态、命令和事件共同构成对象行为；状态不是无语义枚举属性，命令不是普通代码方法，事件不是持续状态。
4. 工业应用通过数据连接、表现编排、行为编排和监测定义使用工业对象，不建立第二套对象语义。
5. 定义与实例分离；支持原子对象与组合对象；组合优先，继承受限。
6. 正式采用能力定义、能力实现、能力要求和能力符合性四个概念；不采用“能力合同”作为规范术语。
7. 稳定身份、统一类型、显式引用、约束校验、版本演进和多表示一致是模型基础机制。
8. 模型定义与运行事实必须分离。
9. 工程文件、持久化机制、资产载体、页面实现、发布部署和运行实现可以承载或消费模型投影，但不得反向定义模型语义内核。
10. 外部标准和协议通过 Adapter 与映射规则接入；IEC 61499 不是 Huayan 核心模型或用户主抽象。
11. Huayan 不承担 PLC、DCS、SIS 的确定性控制和功能安全责任。

## 权威关系

模型体系相关事实按以下关系读取：

```text
产品定义与需求
        ↓
Huayan 模型体系总体设计
        ↓
模型详细设计
        ↓
工程聚合、资产、Designer、Runtime 与发布投影
        ↓
Schema、代码、配置和测试机器事实
```

- 《Huayan 模型体系总体设计》是模型语义的规范性人类事实源。
- 《Huayan 模型体系设计思维导图》只提供结构化总览，发生歧义时服从总体设计正文。
- Schema、代码和测试负责字段、接口和可执行约束，不得新增与总体设计冲突的产品语义。
- ProjectDocument 仍按 ADR-HY-008 管理持久化契约；本决策不重命名或修改其机器契约。

## 后果

### 正向后果

- 后续模型详细设计拥有统一上位语义；
- Designer、Runtime、工程服务和资产体系可以围绕同一对象语义协作；
- 页面、Tag、协议与代码不再被误认为模型本体；
- 能力相关术语和符合性校验方向得到统一；
- 模型定义、工程事实和运行事实的边界可被持续验证。

### 成本与约束

- 现有文档、Schema 和代码中的相关概念需要按该基线逐步核对；
- 任何模型字段或实现结构都必须先证明符合上位语义；
- 不能以兼容旧代码为理由维持冲突语义；
- 详细设计仍需分别冻结类型系统、对象关系、行为模型、能力体系、约束语言、版本兼容和运行投影。

## 实施要求

1. 在系统架构入口登记总体设计、思维导图和本 ADR。
2. 在 `docs/manifest.yaml` 登记三个独立主题。
3. 在项目术语表登记已批准模型术语，并明确不采用“能力合同”。
4. 模型驱动核心架构、模型与资产详细设计及后续下位文档必须引用总体设计。
5. 后续模型详细设计不得重新讨论已冻结的总体结构，确需改变时必须先修订本 ADR 和总体设计。
6. 不在本次实施中修改 ProjectDocument Schema、C++ 类或 Runtime 实现。

## 约束与限制

本 ADR 不冻结模型元素字段、类型系统机器格式、状态机表达语言、规则语言、约束语言、能力机器格式、兼容算法或 Runtime 投影结构；这些内容进入后续专项详细设计。

## 相关文档与追踪

- [Huayan 模型体系总体设计](../Huayan模型体系总体设计.md)
- [Huayan 模型体系设计思维导图](../Huayan模型体系设计思维导图.md)
- [Huayan 模型驱动核心架构](../模型驱动核心架构.md)
- [ADR-HY-008：ProjectDocument 持久化契约与旧工程格式](ADR-HY-008-ProjectDocument持久化契约.md)
- GitHub Issue #1149

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-07-30 | 采用 Huayan 模型体系 V1.1 作为总体设计基线 | 架构负责人 | 项目负责人 |