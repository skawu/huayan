---
doc_id: HY-SW-MODEL-IMPLEMENTATION-W1-HANDOFF-001
title: Huayan 模型体系实施第一阶段 Agent 交接说明
locale: zh-CN
document_type: model-system-implementation-agent-handoff
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: target
product_baseline: all
document_revision: "1.0"
owner: software-design-owner
reviewers: [architecture-owner, qa-owner]
approver: project-owner
approved_on: 2026-08-01
effective_on: 2026-08-01
last_reviewed: 2026-08-01
review_due: 2027-02-01
classification: internal
retention_class: product-lifecycle
source_doc_id: HY-SW-MODEL-IMPLEMENTATION-W1-001
source_commit: null
supersedes: []
trace_links: []
generated_from: null
---

# Huayan 模型体系实施第一阶段 Agent 交接说明

## 接管任务

从 M1-01“强类型身份与规范 UUID”开始执行，不启动 M1-02～M1-04。

## 必读顺序

1. 《Huayan 模型体系总体设计到详细设计落地总览》；
2. D1《模型核心语义详细设计》中的稳定身份、定义版本和引用边界；
3. D7《约束、校验、版本与迁移详细设计》中的身份连续性和版本规则；
4. D9《模型机器契约、C++ 领域模型与编译器详细设计》中的公共机器原语、C++ 模块和实施阶段；
5. 《Huayan 模型体系工程实施计划》；
6. 《Huayan 模型体系工程实施第一阶段任务分解》；
7. 《Huayan 模型体系实施第一阶段验收清单》。

## M1-01 执行指令

### 目标

建立无 Qt 的强类型身份和规范 UUID 基础模块，为全部模型定义、工程实例、资产、诊断和运行投影提供统一身份值对象。

### 允许修改

- 新增标准 C++20 模型基础模块；
- 新增 ID/UUID 头文件、实现、CMake 和单元测试；
- 新增最小公共 API 文档；
- 为新模块接入现有构建与测试体系。

### 禁止修改

- 不替换现有 DTO 字段；
- 不修改 ProjectDocument、Kit 或其他 Schema；
- 不修改 Designer、Runtime、服务和业务流程；
- 不引入 Qt 或未经批准的第三方库；
- 不修改 D1～D9 文档语义；
- 不顺手处理 M1-02 的版本和引用。

### 分支与 PR

- 分支：`feat/model-m1-01-strong-identities`；
- 创建 Draft PR；
- PR 只包含 M1-01；
- PR 正文必须列出文件范围、API、测试命令、测试结果、构建结果、兼容影响和停止条件检查。

### 验收证据

- 编译期身份类型不可互换的测试；
- UUID 规范解析和格式化测试；
- 非法、非规范和空输入负面测试；
- 相等、排序与散列测试；
- 无 Qt 依赖证据；
- Windows/MSVC 本地构建与测试输出摘要。

### 停止条件

发现必须修改工程格式、必须依赖 Qt、现有正式 UUID 规则冲突或需要新增身份语义时立即停止并报告，不得扩大修改范围。

## 完成后的动作

M1-01 PR 通过评审并合并后，从最新 `main` 创建 M1-02 分支。不得在 M1-01 分支提前实现版本和引用。

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-08-01 | 建立本地高级开发工程师 Agent 的 M1-01 完整交接指令 | 软件设计负责人 | 项目负责人 |
