---
doc_id: ADR-HY-006
title: 源码目录、复用代码与进程装配边界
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
reviewers: []
approver: project-owner
approved_on: 2026-07-29
effective_on: 2026-07-29
last_reviewed: 2026-07-29
review_due: 2027-01-29
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links: ["#942", "#946"]
generated_from: null
---

# ADR-HY-006：源码目录、复用代码与进程装配边界

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| ADR-HY-006 | 1.0 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-07-29 | 2026-07-29 |
<!-- DOC-CONTROL:END -->

## 目的

冻结顶层源码目录、可复用代码和独立进程的职责边界，消除旧 designer/runtime/shared 结构与现行 apps/services/src 结构并存造成的歧义。

## 适用范围

适用于仓库顶层目录规划、CMake 装配、模块依赖、跨进程契约、二次开发 SDK 和后续代码迁移。

## 目标读者

架构负责人、开发负责人、模块 Owner、构建维护者和代码评审人员。

## 决策

| 目录 | 唯一职责 | 禁止内容 |
|---|---|---|
| apps/ | 用户应用、Qt/QML UI、应用组合根与 UI Adapter | 可复用领域规则、后台服务实现 |
| services/ | 后台进程入口、配置、公开 API Adapter、健康检查与生命周期装配 | UI、可复用业务逻辑 |
| src/ | 可复用的标准 C++ 平台能力，不拥有独立产品进程身份 | 进程入口、产品 UI |
| schemas/ | 跨模块、跨进程、工程文件与适配器的机器契约 | 手工维护的第二份说明性镜像 |
| sdk/ | 面向二次开发者的稳定公开 SDK | 内部共享代码杂物 |
| deploy/ | 安装、编排、镜像、环境与现场交付资产 | 产品源码 |
| tests/ | 契约、单元、集成、系统测试与测试夹具 | 正式规范事实源 |
| tools/ | 构建、生成、迁移、质量与仓库治理工具 | 产品运行逻辑 |
| assets/ | 设计资产、产品资源与受控素材 | 运行逻辑 |

## src 依赖层级

依赖只允许由外向内：infrastructure、adapters、gateways、protocols、storage 可以依赖 application、runtime、domain、foundation；application 和 runtime 可以依赖 domain、foundation；domain 只能依赖 foundation；foundation 不依赖其他业务层。

src 中稳定的目标层包括 foundation、domain、application、runtime、gateways、protocols、storage、infrastructure 和 adapters。其他现存目录必须登记为稳定专项目录或迁移目录，不得继续由 common、shared 或 contracts 兜底。

## 契约边界

- 跨进程和序列化契约只在 schemas 中建立机器事实源。
- C++ 端口与接口归入其所属领域或应用层，不建立无归属的第二公共层。
- services 可以依赖 src，src 不得依赖 services。
- apps 通过应用端口或公开契约使用核心能力，UI 类型不得进入领域层。

## 迁移状态

| 现存内容 | 状态 | 处理原则 |
|---|---|---|
| src/common | transition | 拆分到明确基础层或 Qt Adapter |
| src/contracts | transition | 按契约所有权回迁到领域、应用或 schemas |
| src/iec61499 | transition-specialized | 保留专项语义，移除内层 Qt 耦合 |
| src/platform、src/model 等专项目录 | review-required | 逐项确认稳定层或目标迁移层 |
| 旧 designer/runtime/shared 目标描述 | superseded | 只保留历史追踪，不再作为目标结构 |

## 验证与门禁

- 阻断 services 到 apps、src 到 services、内层到 Qt 的反向依赖。
- 新增 common、shared、contracts 类兜底目录必须先有 ADR。
- 目录移动必须在稳定端口和回归测试建立后执行，不以重命名冒充架构迁移。

## 后果

进程身份、复用逻辑和机器契约各有唯一归属。旧目录可在迁移期保留，但不能再获得目标架构地位。

## 约束与限制

本 ADR 只裁决边界和迁移状态，不授权在阶段 B 批量移动源码。

## 相关文档与追踪

- 阶段 B：GitHub Issue #942
- D2：GitHub Issue #946
- src/README.md
- services/README.md

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-07-29 | 按 D2 Owner 裁决冻结目录和进程边界 | 架构负责人 | 项目负责人 |
