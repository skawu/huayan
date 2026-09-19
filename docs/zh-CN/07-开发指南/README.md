---
doc_id: HY-DOC-CAT-07
title: 开发指南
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
owner: development-owner
reviewers:
  - software-design-owner
  - qa-owner
approver: project-owner
approved_on: 2026-07-29
effective_on: 2026-07-29
last_reviewed: 2026-09-15
review_due: 2027-01-29
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links:
  - "#931"
  - "#932"
  - "#948"
  - "#1007"
  - "#1015"
  - "#2762"
generated_from: null
---

# 开发指南

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-07 | 1.1 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 开发负责人 | 项目负责人 | 2026-07-29 | 2026-09-15 |
<!-- DOC-CONTROL:END -->

## 目的

为 Huayan 平台开发、二次开发、集成开发和 AI Agent 提供统一开发入口，并明确当前可执行事实与已批准目标能力。

## 适用范围

覆盖开发者快速开始、本地构建测试、代码风格与命名、源码边界、Designer/Runtime、服务、Adapter、SDK 和示例的中央索引。

## 目标读者

平台开发、二次开发、集成开发、测试工程师、贡献者和 Coding Agent。

## 本类别内容

- [开发者快速开始](开发者快速开始.md)（已生效，优先读取）
- [Huayan 统一构建使用指南](统一构建使用指南.md)（已生效，包含 current/target/transition）
- [Huayan 代码风格与命名规范](代码风格与命名规范.md)（评审中；Qt/QML-facing 与 Qt-free C++ 分层基线）
- [源码目录边界](../../../src/README.md)（代码旁事实入口）
- 组件局部构建、运行和测试事实继续与代码共置。

## 使用顺序

1. 从“开发者快速开始”执行当前受支持的开发入口。
2. 从“统一构建使用指南”判断统一编排器各阶段是否已成为 current。
3. 修改源码前读取“代码风格与命名规范”、ADR-HY-006、`src/README.md`、组件 README 和当前 Atomic Task；评审中规范只按其明确生效范围使用，不得把未验证 machine gate 伪装为 blocking。
4. 按改动范围运行最小充分验证，记录环境、命令、结果和限制。

## 约束与限制

- 中央指南不复制 CMake target、Schema 字段或组件局部事实。
- `effective` 不等于目标能力已经实现；具体 current/target 状态以对应文档和机器事实为准。
- 目标命令或 machine gate 只有在 merged-main 与对照验证证据完整后才能替代当前入口或升级为 blocking。
- 动态任务、验证记录与完成度进入 GitHub Issue/PR。

## 相关文档与追踪

- [构建系统设计](../05-软件设计/构建系统设计.md)
- [发布构建与制品验证规范](../11-版本发布/发布构建与制品验证规范.md)
- GitHub Issue #931、#948、#1007、#1015、#2762

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.1 | 2026-09-15 | 登记代码风格与命名规范评审入口，明确 machine gate 未经验证不得宣称 blocking | 开发负责人 | 评审中 |
| 1.0 | 2026-07-29 | 建立开发者快速开始，转正构建指南并关闭 P0-DEV | 开发负责人 | 项目负责人（已通过） |
| 0.2 | 2026-07-29 | 登记统一构建使用指南 | 文档治理负责人 | 项目负责人（D6 已通过） |
| 0.1 | 2026-07-28 | 建立开发指南类别入口 | 文档治理负责人 | 项目负责人（D6 已通过） |
