---
doc_id: HY-DOC-CAT-13
title: 过程产物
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
owner: documentation-governance-owner
reviewers: [project-owner, architecture-owner]
approver: project-owner
approved_on: 2026-09-19
effective_on: 2026-09-19
last_reviewed: 2026-09-19
review_due: 2027-03-19
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links: ["#2745"]
generated_from: null
---

# 过程产物

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-13 | 1.0 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 文档治理负责人 | 项目负责人 | 2026-09-19 | 2026-09-19 |
<!-- DOC-CONTROL:END -->

## 目的

为"**非正式事实源、但需长期可追溯**"的过程产物提供唯一官方位置，消除"正式文档 / GitHub 协作"两极之间的归属空白（`#2745` P0-3），使 TD/WBS 规划与追踪矩阵、一致性审查与复审报告、详细设计思维导图、迁移与实施方案不再越位挤入 `04-系统架构` 等正式事实源类别。

## 适用范围

覆盖以下四类过程产物：

1. **TD/WBS 规划与追踪制品**：技术设计分解、工作分解结构、能力—架构映射矩阵与一致性追踪；
2. **审查 / 复审 / 评估报告**：针对既生效文档的一致性、完整性审查与复审记录；
3. **详细设计思维导图**：正式详细设计文档的配套摘要导图；
4. **迁移与实施方案**：文档体系、模型或工程结构的迁移/重构实施方案。

不覆盖：正式产品/需求/架构/设计事实源（进 `00-文档治理`～`12-用户文档` 对应类别）、动态任务与单次评审意见（进 GitHub Issue/PR）、机器可读字段契约（进 `schemas/`、代码、CMake、清单）。

## 目标读者

项目负责人、文档治理负责人、架构负责人、需求与软件设计人员、开发与测试人员、QA 与发布人员、交付人员，以及执行文档迁移与评审任务的 AI Agent。

## 约束与限制

1. 本类别**不是**正式事实源类别：其内容 `normative_level` 一律为 `informative` 或 `non-normative`，引用时不得与正式事实源冲突；冲突时以正式事实源为准。
2. 本类别内容**不得**作为需求、架构或设计的唯一依据；如需成为长期基线，必须先升格为对应正式类别的文档并更新 `docs/manifest.yaml`。
3. 新增过程产物必须先在本文件"本类别内容"登记，再落盘；不得在其他类别下新增过程产物（由 `test_process_artifact_placement` 门禁防回流）。
4. 一次性过程产物（单次评审意见、进度、交接、执行日志）仍按 `AGENTS.md` 与 `docs/README.md` 规则进入 GitHub Issue/PR，不入住本类别。
5. 目录命名遵守 `DOC-INV-01`（`NN-四字名称`）；派生语言目录名以 `tools/docs/rules.json` 白名单为准。

## 本类别内容

### TD/WBS 规划与追踪制品（16）

- [TD01-WBS01 能力—架构映射矩阵](TD01-WBS01-能力-架构映射矩阵.md)
- [TD01-WBS02 现有架构文档一致性审查](TD01-WBS02-现有架构文档一致性审查.md)
- [TD01-WBS03 总体设计缺口与下游详细设计分类](TD01-WBS03-总体设计缺口与下游详细设计分类.md)
- [TD01-WBS04 架构变更候选与 ADR 待办](TD01-WBS04-架构变更候选与ADR待办.md)
- [TD02-WBS01 模块与编译单元划分](TD02-WBS01-模块与编译单元划分.md)
- [TD02-WBS02 模块职责与依赖方向](TD02-WBS02-模块职责与依赖方向.md)
- [TD02-WBS03 实现层类型职责规范](TD02-WBS03-实现层类型职责规范.md)
- [TD02-WBS04 Qt 与纯 C++ 技术边界](TD02-WBS04-Qt与纯C++技术边界.md)
- [TD02-WBS05 架构依赖红线与自动检查方案](TD02-WBS05-架构依赖红线与自动检查方案.md)
- [TD03-WBS01 ProjectDocument 顶层 Schema](TD03-WBS01-ProjectDocument顶层Schema.md)
- [TD03-WBS02 工程子域组织结构](TD03-WBS02-工程子域组织结构.md)
- [TD03-WBS03 引用与资源组织](TD03-WBS03-引用与资源组织.md)
- [TD03-WBS04 保存事务与异常恢复数据契约](TD03-WBS04-保存事务与异常恢复数据契约.md)
- [TD03-WBS05 Schema 版本与兼容机制](TD03-WBS05-Schema版本与兼容机制.md)
- [TD04-WBS01-02 统一标识与引用规范](TD04-WBS01-02-统一标识与引用规范.md)
- [TD04-WBS03-05 版本迁移与兼容机制](TD04-WBS03-05-版本迁移与兼容机制.md)

### 审查 / 复审 / 评估报告（4）

- [Huayan 模型体系 D1-D9 完整性审查报告](Huayan模型体系D1-D9完整性审查报告.md)
- [Huayan 模型体系设计 0.13 一致性复审报告](Huayan模型体系设计0.13一致性复审报告.md)
- [Huayan 模型体系设计完整性审查报告](Huayan模型体系设计完整性审查报告.md)
- [Huayan 模型体系设计系统性复审报告](Huayan模型体系设计系统性复审报告.md)

### 详细设计思维导图（10）

- [Huayan 模型体系设计思维导图](Huayan模型体系设计思维导图.md)
- [Huayan 对象结构关系与组合详细设计思维导图](Huayan对象结构关系与组合详细设计思维导图.md)
- [Huayan 工业应用模型详细设计思维导图](Huayan工业应用模型详细设计思维导图.md)
- [Huayan 模型技术域投影详细设计思维导图](Huayan模型技术域投影详细设计思维导图.md)
- [Huayan 模型机器契约 C++ 领域模型与编译器详细设计思维导图](Huayan模型机器契约C++领域模型与编译器详细设计思维导图.md)
- [Huayan 模型核心语义详细设计思维导图](Huayan模型核心语义详细设计思维导图.md)
- [Huayan 状态命令与事件行为模型详细设计思维导图](Huayan状态命令与事件行为模型详细设计思维导图.md)
- [Huayan 类型系统单位与值语义详细设计思维导图](Huayan类型系统单位与值语义详细设计思维导图.md)
- [Huayan 约束校验版本与迁移详细设计思维导图](Huayan约束校验版本与迁移详细设计思维导图.md)
- [Huayan 能力体系详细设计思维导图](Huayan能力体系详细设计思维导图.md)

### 迁移与实施方案（2）

- [Huayan 项目文档体系重构实施方案](文档体系重构实施方案.md)（HY-DOC-GOV-001，同时登记于 `docs/manifest.yaml`）
- [工业资产包物理权威接纳技术方案](工业资产包物理权威接纳技术方案.md)（HY-ARCH-ASSET-074，草稿，仅供技术评审，不构成有效规范）

## 相关文档与追踪

- [文档信息架构](../00-文档治理/文档信息架构.md)：本类别在信息架构中的位置（L2 十四类信息域之 `13-过程产物`）。
- [文档分类与存放规则](../00-文档治理/文档分类与存放规则.md)：过程产物的分类裁决行。
- [文档编号与元数据规范](../00-文档治理/文档编号与元数据规范.md)、[文档状态与评审规范](../00-文档治理/文档状态与评审规范.md)。
- 追溯：`#2745`（目录重构审查，P0-3 规划缺口）、`#2836`（同批治理载体）。
- 防回流门禁：`cmake/scripts/tests/test_process_artifact_placement.cmake`（标签 `boundary`）。

## 修订记录

| 版本 | 日期 | 说明 | 内容责任人 | 批准人 |
|---|---|---|---|---|
| 1.0 | 2026-09-19 | 新建类别：登记首迁移的 31 件过程产物（TD/WBS 16、审查报告 4、思维导图 10、迁移实施方案 1），关闭 `#2745` P0-3 规划缺口 | 文档治理负责人 | 项目负责人 |
