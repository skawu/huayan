---
doc_id: HY-ARCH-RT-001
title: Huayan Runtime 架构
locale: zh-CN
document_type: runtime-subsystem-architecture
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.0"
product_baseline: all
owner: architecture-owner
reviewers: [requirements-owner, software-design-owner, security-compliance-owner, operations-owner, qa-owner]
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
trace_links: ["#930", "#942", "#996"]
generated_from: null
---

# Huayan Runtime 架构

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-ARCH-RT-001 | 1.0 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-07-29 | 2026-07-29 |
<!-- DOC-CONTROL:END -->

## 目的

定义 Runtime 装载和执行已发布工业应用的稳定责任、内部能力、外部控制边界及运行协作，避免把当前单进程实现、目标部署单元和 Runtime UI 混写。

## 适用范围

覆盖 Runtime Qt 应用、运行装载、engine/binding/monitor、适配、历史、诊断和受控外部请求。13 个服务身份与成熟度只由 ADR-HY-007 登记。

## 目标读者

架构、Runtime、后台服务、适配、集成、安全、测试、交付和运维人员。

## 架构角色

Runtime 是已发布工业应用的运行宿主与用户交互入口之一。它解释已批准工程语义、维护运行实例、呈现状态并发起受控请求；不替代 PLC、DCS、SIS、设备控制器及其实时控制、联锁、保护和功能安全职责。

## 模块与能力边界

| 区域 | 责任 | 禁止 |
|---|---|---|
| Runtime Qt 应用/UI | 页面呈现、状态、告警、趋势、诊断和用户请求 | 直连协议、拥有业务执行规则 |
| Runtime 装载与生命周期 | 校验制品/工程版本、建立实例、启动停止、失败结果 | 装载未验证或不兼容内容 |
| runtime.engine | 运行实例、状态、规则、动作与生命周期闭环 | UI、协议会话、长期历史 |
| runtime.binding | 绑定解析、求值、质量传播和受控写回 | 设备会话、告警生命周期 |
| runtime.monitor | 告警、实时趋势、健康和运行诊断 | 动作执行、长期历史所有权 |
| adapter.* | 协议会话、外部地址映射、时间/质量/错误 | 业务规则、权限最终裁决 |
| storage.history | 历史写入、查询和保留 | 实时告警决策 |
| 发布/版本/部署协作 | 制品、兼容、配置、部署和回滚证据 | 运行期静默改变工程语义 |

## 输入与输出

- 输入：已批准的工程/制品引用、版本与兼容结果、受控配置、外部数据与质量、用户或系统请求。
- 输出：运行状态、绑定结果、告警/趋势/诊断、动作结果、历史写入和审计关联。
- 工程事实与运行状态分离：Runtime 不把实时值或临时诊断写回为工程定义；需要持久化的变更必须回到受控工程和发布链。

## 启动与装载

1. 核验制品身份、完整性、工程版本、依赖、配置边界和兼容结果。
2. 失败时停止装载并给出可分类、可定位结果，不回退到未知工程或隐式默认路径。
3. 建立运行实例、绑定和监测上下文，再启动经批准的 Adapter 与历史能力。
4. 形成版本、工程摘要、配置、启动结果和诊断证据。
5. 无云、无外部 AI 和外部网络受限时，批准的现场核心路径仍可运行。

## 数据与事件协作

外部数据经 Adapter 进入受控运行边界，保留来源、时间、质量和错误状态；binding 将运行值映射到模型目标；engine 解释状态、规则和动作；monitor 管理告警、实时趋势和诊断；history 保存长期事实。用户请求必须得到接受、拒绝、失败或完成等明确最终结果，不以 UI 点击等同执行成功。

## 写入与在线变更

任何写入、部署或在线变更必须经过身份、最小权限、输入校验、工程/运行差异、外部控制约束、结果反馈和审计。Runtime/Backend 可以拒绝请求；Designer 或 Runtime UI 的确认不得绕过 PLC/DCS/SIS 和设备控制器的最终许可。本文不批准绕过发布链的通用热修改。

## 故障、恢复与可观测性

- 装载、适配、绑定、规则、动作、监测、历史和审计失败具有分类边界与关联标识。
- 超时、无效质量、越权、重放、不兼容和依赖失效默认失败关闭。
- 重试、降级、回滚和恢复不得伪造质量、隐藏最终状态或改变权限与工程语义。
- 健康、资源和性能数值由版本质量预算与 L6 证据规定。

## 扩展面

新增协议通过受控 Adapter 和机器/公开契约接入；新增运行能力优先作为 engine、binding 或 monitor 内部能力评估。只有独立伸缩、隔离、故障域、数据所有权或部署价值得到证据并通过 ADR，才能成为新的部署单元。

## 当前、目标与迁移

| 状态 | 事实 |
|---|---|
| current | Qt Runtime、历史嵌入式运行类和 13 个服务构建目标并存；多数目标服务仍为 skeleton。 |
| target | Runtime 应用与 engine/binding/monitor、Adapter、history 通过版本化端口和明确数据所有权协作。 |
| transition | 旧 frontend/backend 类名、runtime 目录和单进程实现保留兼容，但不获得目标架构身份。 |
| candidate | MQTT/NATS/gRPC、容器/K3S、独立 auth/audit/resource 等须另行裁决。 |

## 质量与安全关注

运行必须确定性装载、失败关闭、可诊断、可恢复并保持审计关联；扩展和制品需验证来源、完整性、版本和权限。Runtime 不默认声明安全认证、SIL/PL 或功能安全能力。

## 验证关注

制品装载、版本兼容、无云运行、数据质量、绑定/规则/动作、告警趋势、越权写入、协议失效、历史故障、恢复回滚、资源稳定性和审计完整性共同构成验收证据。

## 约束与限制

本文不指定内部 IPC、消息总线、数据库、线程调度、单机/容器/集群拓扑、协议库或性能阈值；不提升任何服务当前成熟度。

## 相关文档与追踪

- [模型驱动核心架构](模型驱动核心架构.md)
- [Designer 架构](Designer架构.md)
- [运行视图](运行视图.md)
- [ADR-HY-007](ADR/ADR-HY-007-服务能力与成熟度目录.md)
- [安全需求](../03-需求规格/安全需求.md)
- GitHub Issue #996

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-07-29 | 建立 Runtime 装载、执行、监测、外部控制与迁移边界 | 架构负责人 | 项目负责人 |
