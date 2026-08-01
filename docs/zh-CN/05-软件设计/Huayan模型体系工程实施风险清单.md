---
doc_id: HY-SW-MODEL-IMPLEMENTATION-RISK-001
title: Huayan 模型体系工程实施风险清单
locale: zh-CN
document_type: model-system-implementation-risk-register
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
product_baseline: all
document_revision: "1.0"
owner: software-design-owner
reviewers: [architecture-owner, runtime-owner, designer-owner, qa-owner]
approver: project-owner
approved_on: 2026-08-01
effective_on: 2026-08-01
last_reviewed: 2026-08-01
review_due: 2026-09-01
classification: internal
retention_class: product-lifecycle
source_doc_id: HY-SW-MODEL-IMPLEMENTATION-PLAN-001
source_commit: null
supersedes: []
trace_links: []
generated_from: null
---

# Huayan 模型体系工程实施风险清单

| 风险 | 后果 | 控制措施 | 首次控制阶段 |
|---|---|---|---|
| 从现有 DTO 反推目标模型 | 形成第二套语义 | D1～D9 为唯一设计输入，旧 DTO 仅兼容读取 | 阶段 I |
| 核心模块引入 Qt | Designer/Runtime 与模型内核耦合 | 标准 C++20 模块与依赖扫描 | 阶段 I |
| ID 继续使用普通字符串 | 引用误用和身份漂移 | 强类型身份、禁止隐式转换 | M1-01 |
| 版本范围进入发布或 Runtime | 运行结果不可重复 | 有效与发布阶段锁定具体版本 | M1-02 |
| 错误接口只返回 bool | 丢失原因和定位 | Result、Diagnostic、Evidence | M1-03 |
| 摘要混入时间或路径 | 构建不可重复 | 三类摘要职责与规范序列化 | M1-04 |
| 建立第二工程根 Schema | 工程事实源分裂 | 强化现有 ProjectDocument 根 | 阶段 II |
| Schema 与 C++ 一一机械映射 | 技术结构反向绑架语义 | 聚合、值对象、IR 和适配层分离 | 阶段 III |
| 增量校验成为发布权威 | 漏检阻断问题 | 发布前强制完整编译 | 阶段 V |
| Designer 直接写 JSON | 绕过领域命令和校验 | ProjectSession/EditCommandService | 阶段 VI |
| Runtime 静默迁移 | 运行事实不可追踪 | 接纳前完成显式迁移 | 阶段 VI |
| 旧模型长期双写 | 双事实源持续存在 | 停止旧写出并设置退场门禁 | 阶段 VII |

## 管理规则

- 每个 PR 必须检查本清单并说明是否新增风险；
- 新风险必须指向明确控制任务和验收证据；
- 不能通过“后续再处理”接受会形成双事实源的风险；
- 涉及模型语义变更的风险必须停止并交由架构裁决。

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-08-01 | 建立模型体系工程实施风险及阶段控制措施 | 软件设计负责人 | 项目负责人 |
