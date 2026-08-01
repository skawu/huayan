---
doc_id: HY-SW-MODEL-IMPLEMENTATION-W1-ACCEPTANCE-001
title: Huayan 模型体系实施第一阶段验收清单
locale: zh-CN
document_type: model-system-implementation-acceptance-checklist
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: target
product_baseline: all
document_revision: "1.0"
owner: qa-owner
reviewers: [architecture-owner, software-design-owner]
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

# Huayan 模型体系实施第一阶段验收清单

## M1-01

- [ ] 新增模块不依赖 Qt；
- [ ] DefinitionId、ElementId、ObjectInstanceId、ArtifactId 等不可隐式互转；
- [ ] UUID 规范字符串为小写、带连字符形式；
- [ ] 空值、非法字符、错误长度和非规范输入被拒绝；
- [ ] 相等、排序、散列行为稳定；
- [ ] 不批量修改现有 DTO；
- [ ] Windows/MSVC 构建通过；
- [ ] 单元测试及负面测试通过。

## M1-02

- [ ] SemanticVersion 比较规则完整；
- [ ] 预发布和构建元数据规则正确；
- [ ] VersionRange 解析与匹配可验证；
- [ ] 有效与发布引用锁定具体版本；
- [ ] 各引用类型不可误用；
- [ ] 不存在“无解则使用最新版”的回退；
- [ ] 负面测试覆盖类别不符、目标缺失和范围无解。

## M1-03

- [ ] DiagnosticCode 与显示文本分离；
- [ ] SourceLocation 与 ElementLocation 可同时表达；
- [ ] 阻断、错误、警告和信息级别可稳定判定；
- [ ] Result<T> 不丢失失败原因；
- [ ] DiagnosticSet 支持聚合、排序、过滤和阻断判断；
- [ ] Evidence 记录输入摘要、规则版本、输出和依赖；
- [ ] 核心实现无 Qt。

## M1-04

- [ ] 规范 UTF-8；
- [ ] 无序集合按稳定身份排序；
- [ ] 有业务意义顺序得到保留；
- [ ] SemanticDigest、ContentDigest、BuildDigest 职责分离；
- [ ] 构建时间不进入 SemanticDigest；
- [ ] SHA-256 输出稳定；
- [ ] 相同语义、不同输入顺序产生相同语义摘要；
- [ ] 阶段 I 全量构建和测试通过。

## 阶段出口

- [ ] 公共 API 清单形成；
- [ ] 无 Qt 依赖扫描通过；
- [ ] 无新增自由字符串身份路径；
- [ ] 无 ProjectDocument 或 Kit 机器契约修改；
- [ ] 阶段 II 可直接依赖阶段 I 公共模块；
- [ ] 所有 PR 均有可复核的构建和测试证据。

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-08-01 | 建立 M1-01～M1-04 与阶段出口验收清单 | 质量负责人 | 项目负责人 |
