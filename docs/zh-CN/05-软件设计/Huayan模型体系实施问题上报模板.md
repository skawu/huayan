---
doc_id: HY-SW-MODEL-IMPLEMENTATION-ESCALATION-001
title: Huayan 模型体系实施问题上报模板
locale: zh-CN
document_type: model-system-implementation-escalation-template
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
source_doc_id: HY-SW-MODEL-IMPLEMENTATION-PLAN-001
source_commit: null
supersedes: []
trace_links: []
generated_from: null
---

# Huayan 模型体系实施问题上报模板

开发 Agent 触发停止条件时，按以下格式上报：

## 问题摘要

一句话说明阻断点。

## 触发位置

- 当前任务：
- 分支/提交：
- 文件/接口：
- 复现命令：

## 上位设计冲突

- 涉及总体设计或 D1～D9 章节：
- 当前实现为何无法满足：
- 是否涉及语义变更、工程根契约、Qt 隔离或兼容读取：

## 影响范围

- Schema：
- C++：
- Designer：
- Runtime：
- 兼容性：
- 测试：

## 可选方案

### 方案 A

- 做法：
- 优点：
- 缺点：
- 是否改变已冻结语义：

### 方案 B

- 做法：
- 优点：
- 缺点：
- 是否改变已冻结语义：

## 建议

给出推荐方案及理由，但在获得裁决前不得继续扩大修改范围。

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-08-01 | 建立模型体系实施停止条件的问题上报模板 | 软件设计负责人 | 项目负责人 |
