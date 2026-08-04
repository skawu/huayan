---
doc_id: ADR-HY-008
title: ProjectDocument 持久化契约与旧工程格式
locale: zh-CN
document_type: architecture-decision-record
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.1"
product_baseline: all
owner: architecture-owner
reviewers: []
approver: project-owner
approved_on: 2026-08-03
effective_on: 2026-08-03
last_reviewed: 2026-08-03
review_due: 2027-01-29
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links: ["#942", "#944", "#911", "#1209", "#1216"]
generated_from: null
---

# ADR-HY-008：ProjectDocument 持久化契约与旧工程格式

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| ADR-HY-008 | 1.1 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-08-03 | 2026-08-03 |
<!-- DOC-CONTROL:END -->

## 目的

冻结 ProjectDocument 持久化契约的唯一机器事实源、旧格式兼容地位和文档红线，结束多套根 Schema 长期并存。

## 适用范围

适用于 Designer 保存、工程服务管理、发布链读取固定工程修订、Schema 生成参考、旧工程迁移、序列化测试和正式文档；生产 Runtime 只消费已接纳 RuntimePackage，不直接加载 ProjectDocument。

## 目标读者

架构负责人、Designer 与 Runtime 开发者、工程服务开发者、Schema 维护者、测试与文档维护者。

## 唯一事实源

schemas/project-document.schema.json 是工程持久化 ProjectDocument 的唯一目标机器事实源。它当前是与 ProjectRepository 和序列化测试闭环的已验证基线，但在版本、字段约束、Release Baseline 派生以及 RuntimePackage 构建与接纳闭环全部完成前不得称为完全冻结。

Designer 与工程服务围绕同一 ProjectDocument 和工程修订协作；发布链只读取固定、已验证的工程修订形成 Release Baseline，再派生 RuntimeSnapshot 并构建 RuntimePackage。生产 Runtime 不直接读取 ProjectDocument，只装载已接纳 RuntimePackage。Designer 的窗口布局、工作区状态和撤销栈使用独立 sidecar，不进入 ProjectDocument。

## 契约地位

| 路径 | 地位 | 允许用途 | 禁止用途 |
|---|---|---|---|
| schemas/project-document.schema.json | canonical machine source | 新工程持久化、校验、字段参考生成 | 具体工程实例、示例载荷 |
| schemas/project.schema.json | legacy-runtime-project-v0 compatibility | 读取既有工程、迁移验证 | 新目标字段扩展、第二目标根契约 |
| schemas/project/project.schema.json | compatibility metadata candidate | 既有元数据兼容，等待重命名或撤销裁决 | 完整工程契约 |
| docs/huayan/模型与资产/schema/ | superseded mirror | 迁移追踪 | 机器事实源、字段维护 |
| tests/fixtures/ 或等价测试目录 | test evidence | 虚构迁移、round-trip、Runtime 加载夹具 | 正式规范、教程实例 |

## 文档红线

1. 正式文档、Schema 和生成字段参考只描述结构、字段、类型、必填性、约束、引用、版本与兼容规则。
2. 禁止嵌入完整或局部 ProjectDocument JSON 或 YAML 实例。
3. 禁止出现具体项目、页面、资产、模型、点位、绑定、动作、告警、趋势和 Adapter 映射数据或业务示例值。
4. ProjectDocument Schema 禁止使用 examples、示例载荷或演示性默认对象；枚举、格式约束和规范常量不视为具体实例。
5. 虚构测试夹具只能存在于测试目录，不得复制到正式文档或登记为事实源。
6. 教程描述用户步骤和字段规则，不展示持久化载荷；截图不得暴露持久化内容。

## 版本与迁移策略

- 旧格式通过 LegacyProjectV0 到 ProjectDocument 的单向转换器进入目标模型，不长期维持双写。
- 转换器必须提供兼容矩阵、可定位错误报告和回归夹具。
- 转换器完成前保留旧 Schema 与既有测试夹具；删除或重命名必须由独立 Atomic Task 执行。
- draft-04 升级到 2020-12 只有在 validator、引用解析和现有校验闭环均通过后实施，不为追求版本号破坏验证能力。

## 冻结前条件

1. 增加必填 schemaVersion 并定义兼容规则。
2. 收紧 model 中各集合项的类型与引用。
3. 明确 additionalProperties 策略。
4. 统一时间、状态、revision 起点和 ID 语义。
5. 建立 ProjectModel、页面、绑定、动作、规则、告警、趋势和 Adapter 映射的引用或生成关系。
6. 通过序列化 round-trip、旧格式迁移、Release Baseline/RuntimeSnapshot 派生、RuntimePackage 构建与 Runtime 接纳/装载测试。
7. 文档与 Schema 无具体实例的静态门禁持续通过。

## 验证与门禁

- 静态检查递归阻断 ProjectDocument Schema 中的 examples。
- 静态检查阻断正式文档中的 ProjectDocument 实例代码块和测试夹具路径。
- 文档质量工作流在相关 Schema 变化时必须触发。
- docs/manifest.yaml 只登记一个 ProjectDocument canonical machine source。

## 后果

现有设计态兼容格式仍可读取，但不再获得目标架构地位。字段参考从机器事实源生成，文档不再维护第二份持久化样例。

## 约束与限制

本 ADR 不直接修改 ProjectDocument 业务字段或序列化输出；任何结构变化必须先通过兼容性与运行测试。

## 相关文档与追踪

- 阶段 B：GitHub Issue #942
- D4：GitHub Issue #944
- 历史冲突：GitHub Issue #911
- schemas/project-document.schema.json

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.1 | 2026-08-03 | 纠正 ProjectDocument 与生产 RuntimePackage 的交接边界 | 架构负责人 | 项目负责人 |
| 1.0 | 2026-07-29 | 按 D4 Owner 裁决建立唯一契约与无实例红线 | 架构负责人 | 项目负责人 |
