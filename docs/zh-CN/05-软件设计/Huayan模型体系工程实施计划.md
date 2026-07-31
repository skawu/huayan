---
doc_id: HY-SW-MODEL-IMPLEMENTATION-PLAN-001
title: Huayan 模型体系工程实施计划
locale: zh-CN
document_type: model-system-implementation-plan
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: target
product_baseline: all
document_revision: "1.0"
owner: software-design-owner
reviewers: [architecture-owner, runtime-owner, designer-owner, qa-owner]
approver: project-owner
approved_on: 2026-08-01
effective_on: 2026-08-01
last_reviewed: 2026-08-01
review_due: 2027-02-01
classification: internal
retention_class: product-lifecycle
source_doc_id: HY-ARCH-MODEL-IMPLEMENTATION-001
source_commit: null
supersedes: []
trace_links: ["#1195", "#1199"]
generated_from: null
---

# Huayan 模型体系工程实施计划

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-SW-MODEL-IMPLEMENTATION-PLAN-001 | 1.0 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 软件设计负责人 | 项目负责人 | 2026-08-01 | 2026-08-01 |
<!-- DOC-CONTROL:END -->

## 目的

将《Huayan 模型机器契约、C++ 领域模型与编译器详细设计》中的七个实施阶段转换为可交给高级开发工程师 Agent 顺序执行的工程任务体系。

本文只分解实施，不重新解释 D1～D9 模型语义。任何实现便利不得反向修改总体设计及 D1～D9 已冻结结论。

# 1. 实施总目标

最终形成唯一、强类型、可验证、可迁移、可编译的 Huayan 模型实现链：

```text
版本化模型定义与工程文档
→ 解析与规范化
→ 版本解析与引用链接
→ 类型、结构、行为、能力、应用与约束校验
→ 迁移与影响分析
→ RuntimeIR
→ RuntimeSnapshot
→ RuntimePackage
→ Runtime 接纳与激活
```

完成后，Designer、Runtime、资产和发布系统均通过统一模型基础设施工作，不再直接依赖旧字符串袋 DTO 或页面/Tag 中心模型。

# 2. 工程红线

1. 核心模型领域代码使用标准 C++20，不依赖 Qt。
2. `schemas/project-document.schema.json` 保持唯一工程根契约，不创建竞争性工程根格式。
3. 不从现有 `EngineeringModels.h`、`HyProjectDocument.h`、`HyRuntimeModelSnapshot.h` 或 Kit 旧字段反向定义模型语义。
4. 旧实现先通过兼容适配器收敛，再按阶段退场，不允许一次性删除导致现有功能失效。
5. 每个原子任务独立分支、独立 Draft PR、独立构建与测试证据。
6. 前置任务未合并，不启动依赖任务。
7. CI 仅作为证据之一；本地构建、单元测试、契约测试和迁移测试必须给出可复核结果。
8. 任何发现需要改变 D1～D9 语义的情况必须停止，不得由开发 Agent 自行裁决。

# 3. 七阶段实施结构

## 阶段 I：公共基础值对象

目标：建立后续全部模型模块共同依赖的无 Qt 基础层。

原子任务：

- M1-01：强类型身份与规范 UUID；
- M1-02：语义版本、版本范围与结构化引用；
- M1-03：Diagnostic、Result、Evidence 与源位置；
- M1-04：规范序列化、语义摘要和内容摘要。

阶段出口：

- ID 类型不可隐式互换；
- 已有字符串 ID 具有受控解析入口；
- 版本解析与具体版本锁定可测试；
- 所有错误路径可返回结构化诊断；
- 同一语义输入稳定产生同一摘要。

## 阶段 II：Schema 模块化

目标：在不建立第二工程根契约的前提下，建立公共原语、类型、对象、能力、应用、约束、迁移和 Runtime 契约。

原子任务组：

- common 与 type-system Schema；
- object-definition 与 capability-definition Schema；
- application-definition、constraint、migration Schema；
- ProjectDocument 根契约强化；
- 旧 ProjectDocument 与 Kit 兼容读取夹具。

阶段出口：旧工程可读、新工程可验证、模型定义 Schema 不依赖工程根。

## 阶段 III：标准 C++20 领域模型

目标：建立不可变定义聚合、强类型工程聚合、运行聚合和资产聚合。

原子任务组：

- model-foundation；
- model-types；
- model-object；
- model-capability；
- model-application；
- model-engineering；
- model-runtime；
- model-asset；
- Schema/DTO 适配层。

阶段出口：核心模块无 Qt、无自由字符串袋、定义事实与运行事实分离。

## 阶段 IV：解析、链接、校验与迁移

目标：形成从持久化文档到已解析语义图的权威管线。

原子任务组：

- 文档接纳与语法诊断；
- 规范化与旧格式适配；
- 定义目录和版本解析；
- 符号表与引用链接；
- 类型、结构、行为、能力和应用校验；
- 三值约束执行；
- 兼容评估、影响分析和迁移计划执行。

阶段出口：D1～D7 每条核心不变量均有自动化测试映射。

## 阶段 V：模型编译与发布产物

目标：形成确定性、失败关闭的 Runtime 投影与交付物。

原子任务组：

- ResolvedProjectModel；
- RuntimeIR；
- RuntimeSnapshot；
- RuntimePackageManifest；
- 依赖闭包、摘要和签名输入；
- 增量编译缓存；
- 发布前权威完整编译。

阶段出口：相同输入和工具链产生相同摘要；未解析依赖、未满足能力或阻断诊断不能生成可激活包。

## 阶段 VI：Designer、Runtime 与 Adapter 接线

目标：各技术域切换到统一模型基础设施。

原子任务组：

- Designer ProjectSession 与 EditCommandService；
- Qt ViewModel 和 QVariant 适配；
- Runtime Package 接纳、加载和激活；
- Adapter 类型、地址、状态、事件和 Method/Command 映射；
- 资产和发布服务统一调用模型编译器。

阶段出口：QML 不直接修改 ProjectDocument；Runtime 不加载草稿、不解析 VersionRange、不静默迁移。

## 阶段 VII：旧实现退场

目标：删除重复模型和过渡写出路径，建立防回归门禁。

原子任务组：

- 停止写出旧 ProjectDocument DTO；
- 删除或封存 `HyProjectDocument`、`HyRuntimeModelSnapshot`；
- 将 `EngineeringModels.h` 收敛为兼容 DTO 后退场；
- 移除 Qt 核心校验器的权威地位；
- 移除 Kit 旧 `objectTypes/methods/stateMachines` 写出；
- 增加依赖方向、Qt 隔离、唯一根契约和禁止字符串袋门禁。

阶段出口：仓库只保留一套目标领域模型和明确时间窗口内的兼容适配器。

# 4. 依赖 DAG

```text
M1-01 身份
  ↓
M1-02 版本与引用
  ↓
M1-03 诊断与证据
  ↓
M1-04 规范序列化与摘要
  ↓
阶段 II Schema
  ↓
阶段 III 领域模型
  ↓
阶段 IV 解析/校验/迁移
  ↓
阶段 V 编译/发布
  ↓
阶段 VI Designer/Runtime 接线
  ↓
阶段 VII 旧实现退场
```

阶段内部可以在明确无依赖时并行，但当前只有一名高级开发工程师 Agent，默认采用顺序执行，降低多分支合并和事实源漂移风险。

# 5. 原子任务统一执行模板

每项任务必须包含：

1. 目标和对应 D1～D9 上位依据；
2. 允许修改范围；
3. 禁止修改范围；
4. 新增或调整的公共接口；
5. 单元测试、契约测试和负面测试；
6. 本地构建命令与结果；
7. 兼容性和迁移影响；
8. 分支名称和 Draft PR；
9. PR 中的验收证据；
10. 必须停止并请求架构裁决的条件。

# 6. 第一阶段验收矩阵

| 能力 | 主要类型/接口 | 必须验证 |
|---|---|---|
| 强类型身份 | DefinitionId、ElementId、ObjectInstanceId、ArtifactId 等 | 不可隐式互换、规范解析、相等与散列 |
| UUID | Uuid、UuidParser、UuidGenerator | 规范文本、拒绝歧义格式、生成与持久化分离 |
| 版本 | SemanticVersion、VersionRange | 比较、预发布、范围匹配、无最新版漂移 |
| 引用 | DefinitionRef、ElementRef、ObjectMemberRef、ArtifactRef | 类别、具体版本、目标身份和解析失败 |
| 诊断 | Diagnostic、DiagnosticSet、SourceLocation | 严重度、代码、元素定位、问题聚合 |
| 结果 | Result<T>、Failure | 不以 bool 丢失原因、不可忽略阻断诊断 |
| 证据 | Evidence、ValidationEvidence | 输入、规则版本、输出和依赖摘要 |
| 摘要 | SemanticDigest、ContentDigest、BuildDigest | 确定性、不同摘要职责、SHA-256 |

# 7. 停止条件

开发 Agent 遇到以下任一情况必须停止：

- 需要改变 D1～D9 已冻结术语或语义；
- 需要新增第二个 ProjectDocument 根 Schema；
- 需要让核心领域依赖 Qt、QVariant、QObject 或 QJsonObject；
- 需要把普通字符串继续作为跨模块正式身份或引用；
- 需要静默兼容无法确定的旧数据；
- 无法在不破坏现有工程读取的前提下继续；
- 发现现有文档与实现目标存在阻断性矛盾。

停止时必须给出最小复现、受影响范围和两个以上可选方案，不得自行扩大修改范围。

# 8. 完成定义

模型体系工程实施完成必须同时满足：

- 目标 Schema、领域模型、校验迁移和编译管线全部落地；
- Designer、Runtime、Adapter、资产和发布完成接线；
- 旧格式具有明确兼容窗口并停止新增写入；
- 旧重复模型退出权威路径；
- D1～D9 核心不变量均有自动化证据；
- 文档、Schema、C++、测试和 Runtime 行为保持同一语义链。

## 相关文档

- [Huayan 模型体系总体设计到详细设计落地总览](../04-系统架构/Huayan模型体系总体设计到详细设计落地总览.md)
- [Huayan 模型机器契约、C++ 领域模型与编译器详细设计](../04-系统架构/Huayan模型机器契约C++领域模型与编译器详细设计.md)
- [Huayan 模型体系 D1-D9 完整性审查报告](../04-系统架构/Huayan模型体系D1-D9完整性审查报告.md)

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-08-01 | 将 D9 七阶段实施路线拆解为可执行工程计划和第一阶段验收矩阵 | 软件设计负责人 | 项目负责人 |
