---
doc_id: ADR-HY-007
title: 服务能力、部署单元与成熟度目录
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
trace_links: ["#942", "#945"]
generated_from: null
---

# ADR-HY-007：服务能力、部署单元与成熟度目录

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| ADR-HY-007 | 1.0 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-07-29 | 2026-07-29 |
<!-- DOC-CONTROL:END -->

## 目的

建立 Huayan 服务能力、目标部署单元、构建目标和实现成熟度的唯一目录，禁止把目标能力、候选服务和已实现服务混写。

## 适用范围

适用于后台服务规划、CMake 服务装配、服务详细设计、部署拓扑、版本计划和实现状态汇报。

## 目标读者

项目负责人、架构负责人、服务开发者、测试、部署运维和发布负责人。

## 建模规则

服务目录的每个条目必须包含稳定 service_id、中文名、能力标识、负责与不负责内容、数据所有权、公开契约、依赖、部署单元、构建目标、目标状态、实现状态、成熟度、Owner 和追踪关系。

实现状态使用 not-started、skeleton、partial、runnable、verified、deliverable；成熟度不得由是否进入 CMake 推断。进入 CMake 只表示 build-integrated。

## 目标部署目录

| service_id | 中文名 | capability_ids | deployment_unit / build_target | 目标状态 | 当前实现 / 成熟度 |
|---|---|---|---|---|---|
| engineering.project | 工程模型服务 | project.lifecycle, project.document, project.validation | hy-service-engineering-project | target | partial / partial |
| engineering.asset | 工程资产服务 | asset.catalog, asset.version, asset.reference | hy-service-engineering-asset | target | build-integrated / skeleton |
| engineering.package | 发布包服务 | package.build, package.verify | hy-service-engineering-package | target | build-integrated / skeleton |
| engineering.deployment | 部署编排服务 | deployment.plan, deployment.execute | hy-service-engineering-deployment | target | build-integrated / skeleton |
| engineering.release | 发布服务 | release.lifecycle, release.approval | hy-service-engineering-release | target | build-integrated / skeleton |
| governance.version | 版本治理服务 | version.policy, compatibility.matrix | hy-service-governance-version | target | build-integrated / skeleton |
| runtime.engine | 运行引擎服务 | runtime.state, runtime.rule, runtime.action, runtime.lifecycle | hy-service-runtime-engine | target | build-integrated / skeleton |
| runtime.binding | 运行绑定服务 | binding.resolve, binding.evaluate, binding.writeback | hy-service-runtime-binding | target | build-integrated / skeleton |
| runtime.monitor | 运行监测服务 | alarm.lifecycle, trend.realtime, runtime.diagnostics | hy-service-runtime-monitor | target | build-integrated / skeleton |
| adapter.modbus | Modbus 适配服务 | protocol.modbus, adapter.mapping | hy-service-adapter-modbus | target | build-integrated / skeleton |
| adapter.mqtt | MQTT 适配服务 | protocol.mqtt, adapter.mapping | hy-service-adapter-mqtt | target | build-integrated / skeleton |
| adapter.opcua | OPC UA 适配服务 | protocol.opcua, adapter.mapping | hy-service-adapter-opcua | target | build-integrated / skeleton |
| storage.history | 历史存储服务 | history.write, history.query, retention.policy | hy-service-storage-history | target | build-integrated / skeleton |

## 职责与数据边界

| service_id | 负责 | 不负责 | 数据所有权与主要契约 | 主要依赖 |
|---|---|---|---|---|
| engineering.project | ProjectDocument 生命周期、校验协调与修订 | 资产二进制、部署执行 | 工程元数据与修订；ProjectDocument 契约 | asset、version |
| engineering.asset | 资产登记、版本与引用解析 | 工程聚合、发布审批 | 资产目录和版本；资产契约 | version |
| engineering.package | 可交付包构建与完整性校验 | 现场部署执行 | 包清单和校验结果；Package 契约 | project、asset、version |
| engineering.deployment | 部署计划、目标环境与执行协调 | 发布审批、运行规则 | 部署计划与执行记录；Deployment 契约 | package、release |
| engineering.release | 发布状态、批准和交付基线 | 包内容生成 | 发布记录；Release 契约 | package、version |
| governance.version | 版本策略与兼容性判断 | 业务对象内容 | 兼容矩阵与版本策略；Version 契约 | 无业务服务强依赖 |
| runtime.engine | 运行实例、状态、规则和动作闭环 | UI、历史长期存储 | 运行实例状态；Runtime 命令和事件 | binding、monitor、adapters |
| runtime.binding | 绑定解析、求值和写回 | 协议会话、告警生命周期 | 绑定运行状态；Binding 契约 | engine、adapters |
| runtime.monitor | 告警、实时趋势与运行诊断 | 历史长期存储、动作执行 | 告警状态和监测窗口；Monitor 契约 | engine、history |
| adapter.modbus | Modbus 会话与标准映射 | 业务规则 | 连接和映射运行态；Adapter 契约 | runtime |
| adapter.mqtt | MQTT 会话与标准映射 | 业务规则 | 连接和映射运行态；Adapter 契约 | runtime |
| adapter.opcua | OPC UA 会话与标准映射 | 业务规则 | 连接和映射运行态；Adapter 契约 | runtime |
| storage.history | 历史写入、查询和保留策略 | 实时告警决策 | 历史序列与保留元数据；History 契约 | monitor |

## 能力归并与候选项

- state、rule、action 是 runtime.engine 内部能力，不是当前目标独立进程。
- alarm、trend 是 runtime.monitor 内部能力，不是当前目标独立进程。
- security、audit、resource、CAN、REST、video、simulation、intelligence 等先登记为目标能力或候选服务；只有独立伸缩、隔离、故障域、数据所有权或部署价值得到验证并通过 ADR 后，才可成为部署单元。
- 旧 27 项清单中的有效职责必须映射到本目录的能力或候选项，不得直接删除语义。

## 同步与门禁

services/CMakeLists.txt 是当前 build-integrated 证据；本目录是目标部署与成熟度的唯一人工事实源。services/README.md 必须只链接或复述这 13 个部署单元，不再维护平行口径。

## 后果

Runtime 在目标态收敛为 engine、binding、monitor 三个部署单元。未来拆分需要新证据和 ADR，不以文档命名直接制造微服务。

## 约束与限制

本目录不宣称 13 个服务已经全部实现或可交付；没有测试证据不得将成熟度提升为 verified 或 deliverable。

## 相关文档与追踪

- 阶段 B：GitHub Issue #942
- D3：GitHub Issue #945
- services/CMakeLists.txt
- services/README.md

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-07-29 | 按 D3 Owner 裁决建立 13 个目标部署单元目录 | 架构负责人 | 项目负责人 |
