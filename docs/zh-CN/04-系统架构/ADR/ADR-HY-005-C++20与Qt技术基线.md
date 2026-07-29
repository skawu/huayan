---
doc_id: ADR-HY-005
title: C++20、Qt 6.8 与后台无 Qt 技术基线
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
trace_links: ["#942", "#943", "#931"]
generated_from: null
---

# ADR-HY-005：C++20、Qt 6.8 与后台无 Qt 技术基线

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| ADR-HY-005 | 1.0 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-07-29 | 2026-07-29 |
<!-- DOC-CONTROL:END -->

## 目的

冻结 Huayan 自研 C++、Qt 与宿主工具链的唯一技术基线，阻止旧 C++17 口径和后台 Qt 依赖继续扩散。

## 适用范围

适用于 apps、services、src、sdk、tests、tools 中的自研 C++ 代码，以及 Designer、Runtime、后台服务和协议适配器的构建与依赖设计。

## 目标读者

架构负责人、开发负责人、构建维护者、服务开发者、Qt/QML 开发者和测试人员。

## 背景与证据

- 根 CMake 与 C++ SDK 已强制使用 C++20。
- Designer、Runtime 等图形进程以 Qt 6.8 LTS 为最低 Qt 基线。
- 平台核心、网关和服务构建目标已按标准 C++、无 Qt 依赖方向组织。
- src/common、src/iec61499、src/storage/rustfs 仍含 Qt 依赖，属于迁移债而非目标范例。

## 决策

1. Huayan 自研 C++ 代码统一以 C++20 为最低语言标准，不允许模块自行降级。
2. Designer、Runtime 图形进程使用 Qt 6.8 LTS 和宿主机 Qt 编译环境。
3. 后台服务、领域层、应用层、运行核心、协议、网关与存储代码可复用宿主 Qt 环境中的编译器、CMake 和 Ninja，但不得链接 Qt 库、包含 Qt 头文件或暴露 Qt 类型。
4. 第三方组件如受自身标准限制，必须作为隔离构建目标处理，不得降低 Huayan 自研代码基线。

## 允许边界

- apps 下的图形应用、QML 组合层和 UI Adapter 可以使用 Qt。
- 明确命名、职责单一的 Qt Adapter 可以把标准 C++ 端口转换为 Qt 类型、信号槽和事件循环。
- Qt Adapter 不得拥有领域规则，不得把 Qt 类型反向传入领域层或应用层。

## 迁移例外

| 例外目录 | 当前原因 | 目标状态 | 退出条件 |
|---|---|---|---|
| src/common | 既有共享 Qt 基础设施 | 拆分标准 C++ 基础与 Qt Adapter | 依赖扫描通过且调用方迁移完成 |
| src/iec61499 | 既有 IEC 61499 Qt 模型实现 | 领域模型标准 C++，Qt 仅留适配层 | 模型端口、序列化与回归测试建立 |
| src/storage/rustfs | 既有 Qt 网络/对象封装 | 标准 C++ 存储端口与受控实现 | 存储契约和兼容测试通过 |

例外必须有责任人、迁移 Issue 和退出条件；新代码不得引用例外作为架构先例。

## 验证与门禁

- CI 校验根 CMake 与 SDK 的 C++20 设置。
- CI 扫描后台和内层目标的 Qt6 链接、Qt 头文件与 Qt 类型，受控例外名单之外一律阻断。
- 构建体系必须自动识别宿主 Qt 环境，同时保证后台目标不链接 Qt 库。

## 后果

该决策允许 UI 与 Qt 生态保持高效开发，同时确保后台能力可独立部署、测试和跨工具链复用。现有 Qt 耦合不会被立即删除，但被显式限制为可退出的迁移状态。

## 约束与限制

本 ADR 不授权在本阶段大规模移动或重写上述例外代码；迁移必须由独立 Atomic Task 执行并具备回归测试。

## 相关文档与追踪

- 阶段 B：GitHub Issue #942
- D1：GitHub Issue #943
- 构建体系：GitHub Issue #931
- 根 CMakeLists.txt 与 sdk/cpp/CMakeLists.txt

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-07-29 | 按 D1 Owner 裁决建立唯一技术基线 | 架构负责人 | 项目负责人 |
