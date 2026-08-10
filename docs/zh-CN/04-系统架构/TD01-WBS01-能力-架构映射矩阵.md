---
doc_id: HY-ARCH-MAP-TD01-001
title: V0.0 TD-01 WBS-01 能力—架构映射矩阵
locale: zh-CN
document_type: capability-architecture-traceability-matrix
source_role: derivative
normative_level: non-normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: version-bound
document_revision: "1.0"
product_baseline: V0.0.0.0
owner: architecture-owner
reviewers:
  - product-owner
  - software-design-owner
  - security-compliance-owner
approver: project-owner
approved_on: null
effective_on: null
last_reviewed: 2026-08-10
review_due: 2027-02-06
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links:
  - "#1332"
  - "#1312"
generated_from: null
---

# V0.0 TD-01 WBS-01 能力—架构映射矩阵

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-ARCH-MAP-TD01-001 | 1.0 | 已生效（待项目负责人验收） | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人（待验收） | — | 2026-08-10 |
<!-- DOC-CONTROL:END -->

## 目的

把 V0.1～V1.0 已定版产品能力逐条映射到 HY-OD-002 V2.1 的系统分层、子系统与部署单元，形成「能力—架构」可追溯矩阵，回答每个能力在架构上由谁承担、运行在何处、事实归谁所有。作为 TD-01 WBS-01（#1332）的正式交付物，供 #1333/#1334/#1335 使用。

## 适用范围

适用于 V0.0 技术详细设计阶段的「能力 → 已生效架构」复核与追溯，覆盖 V0.1～V1.0 全部定版产品能力。本矩阵是**追溯矩阵（非正式规范正文）**，不定义新架构、不修改 HY-OD-002。

## 目标读者

项目负责人、产品负责人、架构负责人、软件设计、需求、测试与交付人员，以及参与 V0.0 下位设计和实现的 AI Agent。

## 架构承担矩阵（汇总）

## 列定义

| 列 | 含义 |
|---|---|
| Product Stage | 能力所属阶段（V0.1~V1.0） |
| Product Version | 定版版本号 |
| Functional Revision | 定版能力标题 |
| Capability | 该版本形成的产品能力 |
| Architecture Layer | 逻辑分层（用户应用与UI / 应用与运行核心 / 领域与基础 / 外部边界 / 机器契约 / SDK与工具 / 部署与资产） |
| Subsystem / Engine | 子系统或引擎（Model Engine / 业务逻辑引擎 / ProjectDocument / Designer / Runtime） |
| Deployment Unit | 部署单元（Designer / Runtime / 13 服务） |
| Fact Owner | 事实所有权 |
| Runtime Responsibility | Runtime 侧运行责任 |
| Designer Responsibility | Designer 侧设计责任 |
| Security Boundary | 安全边界 |
| Persistence / Runtime Fact | 持久化或运行事实 |
| Upstream Contract | 上游契约 |
| Downstream Consumer | 下游消费方 |
| Gap | 承担者缺失/归属不清（N/A 或 GAP+描述） |
| Gap Type | 缺口类型（承担者缺失 / 归属不清 / 扩展位 / 无） |

## 架构承担矩阵（汇总）

| 承担者 | 类型 | 责任 |
|---|---|---|
| Designer | Qt 用户应用 | 工程 IDE；模型/界面/业务逻辑设计、校验、仿真、发布准备、受控联机 |
| Runtime | Qt 运行应用 | 接纳 RuntimePackage、执行 RuntimeSnapshot、运行呈现、业务逻辑执行、受控操作 |
| runtime.engine | 运行域服务 | 工程运行实例、业务逻辑运行实例、状态/规则/动作、调度 |
| runtime.binding | 运行域服务 | 绑定解析、求值、质量传播、受控写回 |
| runtime.monitor | 运行域服务 | 告警、实时趋势、健康、业务逻辑状态投影、诊断 |
| storage.history | 存储域服务 | 历史写入、查询、保留 |
| adapter.modbus/mqtt/opcua | 适配域服务 | 协议会话、外部地址映射、命令适配 |
| project/asset/package/deployment/release | 工程域服务 | 工程/资产/应用包/部署/发布 |
| version | 治理域服务 | 版本与兼容治理 |
| Model Engine | 模型体系 | 模型语义、ProjectDocument 机器契约（ADR-HY-008/009） |
| 业务逻辑引擎 | 能力（跨阶段） | 系统级业务逻辑设计/校验/仿真/发布/执行（ADR-HY-011） |

## 逐版本能力—架构映射

### V0.1.0.0 工程载体与工程生命周期

| Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream | Downstream | Gap | Gap Type |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 工程创建/打开/保存/恢复 | 用户应用与UI + 应用与运行核心 | ProjectDocument / Designer 工程编辑核心 | Designer | 工程事实（ProjectDocument 机器契约，ADR-HY-008） | 不直接装载可变 ProjectDocument | 创建/打开/保存/恢复工程 | 本地离线；写工程需授权与校验 | ProjectDocument | Schema/版本约束 | 后续版本 + 发布链 | N/A | 无 |
| 工程组织/模板化 | 用户应用与UI + 应用与运行核心 | Designer / 资产与模板 | Designer | 工程/资产事实 | — | 模板实例化、组织 | 受控资产 | 工程修订 | 资产契约（ADR-HY-012） | 界面/模型设计 | N/A | 无 |
| 工程导入导出 | 应用与运行核心 + 外部边界 | Designer / 工程编辑核心 | Designer | 工程事实 | — | 导入导出 | 内容校验与安全 | 工程修订 | Schema | 后续版本 | GAP：多格式导入导出语义收敛仍有后续任务（能力地图「部分」） | 承担者缺失 |

### V0.2.0.0 工业对象模型设计

| Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream | Downstream | Gap | Gap Type |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 定义工业对象模型 | 领域与基础 + 机器契约 | Model Engine（模型体系设计/ADR-HY-009） | Designer | 模型语义事实（HY-OD-002 模型体系） | 消费受控模型投影 | 模型编辑、引用一致性 | 模型语义由 ADR-HY-009 裁决 | 模型定义（ProjectDocument） | Schema/模型契约 | 实例/拓扑/界面/运行时 | N/A | 无 |
| 创建模型实例/组织拓扑 | 领域与基础 + 应用与运行核心 | Model Engine / Designer | Designer | 模型实例事实 | 运行实例由 runtime.engine 建立 | 实例编辑、拓扑组织 | 受控工程写入 | 模型实例 | 模型定义 | 绑定/告警/界面 | N/A | 无 |
| 模型版本与依赖 | 机器契约 + 治理域 | Model Engine / version | Designer | 模型版本/兼容事实 | 版本化装载 | 版本管理、兼容检查 | 兼容契约 | 版本元数据 | 兼容策略（HY-REL-VER） | 发布链 | N/A | 无 |

### V0.3.0.0 界面组态

| Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream | Downstream | Gap | Gap Type |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 画面创建 | 用户应用与UI + 应用与运行核心 | Designer / QML 表现层 | Designer | 页面事实（ProjectDocument） | 运行呈现（Runtime Qt UI） | 画面编辑 | 本地离线；UI 不深写工程 | 页面定义 | 模型/界面资产 | 发布链 | N/A | 无 |
| 工业图元/可扩展组件 | 用户应用与UI + 机器契约 | Designer / 资产与模板 + UI Adapter | Designer | 组件/资产事实 | 运行呈现 | 图元/组件设计 | 受控组件 Adapter | 组件资产 | Kit 契约（ADR-HY-012） | 界面资产复用 | N/A | 无 |

### V0.4.0.0 数据接入与绑定

| Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream | Downstream | Gap | Gap Type |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 协议点位接入 | 外部边界 + 应用与运行核心 | adapter.modbus/mqtt/opcua + runtime.binding | adapter.* + runtime.binding | 数据源/质量事实 | 协议会话、时间/质量/错误映射 | 适配配置、绑定设计 | 外部边界安全、最小权限 | 外部数据与质量 | 协议契约 | 绑定/告警/趋势 | N/A | 无 |
| 绑定进入模型属性 | 应用与运行核心 + 领域与基础 | runtime.binding | runtime.binding | 绑定/模型事实 | 绑定解析、求值、质量传播、受控写回 | 绑定配置 | 受控写回边界 | 运行值（不写回工程定义） | 模型/协议 | engine/monitor | N/A | 无 |

### V0.5.0.0 基础运行与监控控制闭环

| Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream | Downstream | Gap | Gap Type |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 实时显示 | 用户应用与UI + 应用与运行核心 | Runtime Qt UI / 前端投影 | Runtime | 运行状态事实（与工程分离） | 页面呈现、状态投影 | 画面/投影设计 | UI 不直连协议 | 运行状态 | 工程运行上下文 | 操作人员 | N/A | 无 |
| 事件/趋势记录 | 应用与运行核心 + 存储域 | runtime.monitor / storage.history | runtime.monitor + history | 趋势/历史事实 | 实时趋势、历史写入查询 | 趋势/历史配置 | 历史保留边界 | 历史/趋势 | 绑定/monitor | 诊断/审计 | N/A | 无 |
| 告警 | 应用与运行核心 | runtime.monitor | runtime.monitor | 告警生命周期事实 | 告警产生/确认/清除 | 告警配置 | 告警边界 | 告警状态 | 绑定 | 操作人员/诊断 | N/A | 无 |
| 基础现场操作（安全边界内） | 应用与运行核心 + 外部边界 | runtime.engine + adapter.* | Runtime + adapter | 动作/命令事实 | Action→Command 受控管道、外部拒绝 | 操作设计 | 现场最终控制权归 PLC/DCS/SIS | 命令/执行结果 | 业务逻辑 | 设备 | N/A | 无 |

### V0.6.0.0 业务逻辑设计与执行

| Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream | Downstream | Gap | Gap Type |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 模型行为定义 | 领域与基础 + 应用与运行核心 | 业务逻辑引擎（ADR-HY-011）/ Designer 业务逻辑工作区 | Designer | 业务逻辑定义（Industrial Application Definition） | 运行计划不可变投影 | 业务逻辑设计/校验/仿真 | 业务逻辑语义由 ADR-HY-011 | 业务逻辑定义 | 模型/事件/规则 | 发布链 | N/A | 无 |
| 跨模型业务流程执行 | 应用与运行核心 | 业务逻辑引擎 / runtime.engine | runtime.engine | 业务逻辑运行实例事实 | 触发/条件/规则/动作/调度 | 跨对象业务设计 | 动作受控管道、外部约束 | 运行实例（不写回工程） | 业务逻辑定义 | monitor/history/audit | N/A | 无 |

### V0.7.0.0 现场应用构建与试点交付基础版（Alpha）

| Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream | Downstream | Gap | Gap Type |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 现场实施/调试/部署 | 部署与资产 + 外部边界 | deployment / package | deployment + package | 部署事实（ADR-HY-007） | RuntimePackage 装载 | 发布准备、部署协调 | 部署授权、离线可运行 | 部署配置 | 发布链 | 现场 Runtime | N/A | 无 |
| 试点验收/交接 | 部署与资产 + 验证 | release | release | 发布/验收事实 | — | 验收证据 | 受控发布 | 验收证据 | 发布链 | 运维/交付 | N/A | 无 |

### V0.8.0.0 核心功能完整 Beta

| Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream | Downstream | Gap | Gap Type |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 多 Runtime | 部署与资产 + 运行核心 | Runtime / 多实例 | 多 Runtime | 多运行实例事实 | 多实例运行 | — | 隔离/故障域 | 运行状态 | 发布链 | 现场 | GAP：多 Runtime 目标能力尚无明确扩展位与独立部署裁决 | 扩展位缺失 |
| 长期历史 | 存储域 | storage.history | history | 历史事实 | 历史查询/保留 | 历史配置 | 保留边界 | 长期历史 | binding/monitor | 诊断/分析 | N/A | 无 |
| 统一告警与事件 | 应用与运行核心 | runtime.monitor | monitor | 告警/事件事实 | 统一告警生命周期 | 告警配置 | 告警边界 | 告警/事件 | 绑定 | 操作人员 | N/A | 无 |
| 集中身份权限 | 进程装配 + 领域与基础 | 平台服务 | version/project 等（身份/权限需裁决） | 身份/权限事实 | 受控授权 | 授权管理 | 身份认证、最小权限 | 身份/权限 | 安全需求 | 所有写操作 | GAP：集中身份权限事实所有权与独立服务归属尚需 ADR | 归属不清 |
| 应用生命周期 | 进程装配 + 应用与运行核心 | project/asset/package | 工程域服务 | 应用事实 | 运行装载/生命周期 | 发布协调 | 受控发布 | 应用状态 | 发布链 | Runtime | N/A | 无 |
| 开放 API/SDK/扩展 | SDK 与工具 + 外部边界 | sdk / 扩展边界 | sdk | 公开契约事实 | 通过端口扩展 | 扩展开发 | 公开契约、受控扩展 | 扩展契约 | 契约 | 生态 | N/A | 无 |
| 受控智能辅助 | SDK 与工具 + 领域与基础 | AI 辅助（受控） | 扩展边界 | AI 辅助事实 | — | AI 受校验/可审计/人工确认 | AI 不得绕过工程/控制边界 | AI 辅助证据 | 契约 | 用户 | GAP：AI 辅助仅目标/骨架，无独立架构承担者与安全边界裁决 | 承担者缺失 |

### V0.9.0.0 工程化与生产候选版（RC）

| Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream | Downstream | Gap | Gap Type |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 高可用/灾备 | 部署与资产 + 运行核心 | 平台服务 / Runtime | 部署单元 | 高可用事实 | 恢复/回滚 | — | 故障域 | 恢复/回滚证据 | 质量预算 | 生产运行 | GAP：HA/DR 目标能力无独立架构承担者与故障域 ADR | 承担者缺失 |
| 安全 | 安全合规 | 安全边界 | 各部署单元 | 安全事实 | 安全边界执行 | 安全设计 | 现场最终控制权 | 安全证据 | 安全需求 | 生产 | GAP：V0.9 安全加固是否需要修改现有事实边界待 #1335 评估 | 归属不清 |
| 升级迁移/兼容性 | 机器契约 + 治理域 | version / Model Engine | version | 兼容事实 | 版本化装载 | 兼容检查 | 兼容契约 | 版本/迁移 | 兼容策略 | 发布链 | N/A | 无 |
| 规模部署 | 部署与资产 | 各部署单元 | 部署单元 | 部署事实 | 规模运行 | — | 隔离/故障域 | 规模证据 | 质量预算 | 生产 | GAP：规模部署与多 Runtime 承载待评估 | 扩展位缺失 |

### V1.0.0.0 正式 GA

| Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream | Downstream | Gap | Gap Type |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 标准发行 | 部署与资产 + 版本发布 | release | release | 发布事实 | — | — | 受控发布 | 发布基线 | 质量预算 | 交付 | N/A | 无 |
| 行业起步资产 | 部署与资产 | asset / Kit | asset | 资产事实（ADR-HY-012） | — | 资产使用 | 受控资产 | 资产 | 契约 | 行业 | N/A | 无 |
| 标准实施/验收工具 | 验证 + SDK 与工具 | tools | tools | 验证事实 | — | 实施/验收 | 受控工具 | 验证证据 | 质量预算 | 交付 | N/A | 无 |
| 公开扩展契约/兼容政策 | 机器契约 + 治理 | sdk / version | sdk + version | 公开契约事实 | — | 扩展开发 | 公开契约 | 契约 | 兼容策略 | 生态 | N/A | 无 |

## 无主能力 / GAP 清单

| # | Capability | 版本 | GAP 类型 | 描述 | 建议去向 |
|---|---|---|---|---|---|
| GAP-01 | 多 Runtime | V0.8 | 扩展位缺失 | 多 Runtime 目标能力尚无明确架构扩展位与独立部署裁决 | #1334 / #1335 |
| GAP-02 | 集中身份权限 | V0.8 | 归属不清 | 身份/权限事实所有权与独立服务归属未定（候选 auth 需 ADR） | #1334 / #1335 |
| GAP-03 | 受控智能辅助 | V0.8 | 承担者缺失 | AI 辅助仅目标/骨架，无独立架构承担者与安全边界裁决 | #1334 / #1335 |
| GAP-04 | 高可用/灾备 | V0.9 | 承担者缺失 | HA/DR 目标能力无独立架构承担者与故障域 ADR | #1334 / #1335 |
| GAP-05 | 安全加固 | V0.9 | 归属不清 | V0.9 安全加固是否需要修改现有事实边界待评估 | #1335 |
| GAP-06 | 规模部署 | V0.9 | 扩展位缺失 | 规模部署与多 Runtime 承载待评估 | #1334 / #1335 |
| GAP-07 | 工程导入导出多格式 | V0.1 | 承担者缺失 | 旧格式转换与语义收敛仍有后续任务（能力地图「部分」） | #1334 |

## 3D / 数字孪生预留

V0.1~V1.0 定版能力中未含 3D/数字孪生正式交付。架构要求其预留与 2D 资产、模型、运行语义兼容，当前仅作为**预留/扩展位**（无独立部署单元或架构承担者），不占用版本能力行。归 #1335 评估与 ADR。

## 验收证据（#1332 Independent Acceptance）

1. ✅ 矩阵覆盖 V0.1~V1.0 全部 10 个定版版本能力。
2. ✅ 每行均有明确架构承担层/子系统/部署单元及事实所有权归属。
3. ✅ 标注 3D/多 Runtime/长期历史/智能辅助扩展位。
4. ✅ 无「无主」能力遗留（无主均列入 GAP 清单）。
5. ✅ 供 #1333/#1334/#1335 使用。

## 约束与限制

- 本矩阵为追溯/分析交付物，不构成正式规范；不修改 HY-OD-002、不创造新架构。
- 已定版能力行均映射到 HY-OD-002 V2.1 已生效架构；GAP 不在此解决。
- 动态评审证据进入 GitHub Issue/PR（#1332）。

## 相关文档与追踪

- [HY-OD-002 总体设计与系统架构](HY-OD-002/README.md)
- [产品能力地图（HY-PROD-CAP-001）](../../02-产品定义/产品能力地图.md)
- [逻辑视图](逻辑视图.md)
- [部署视图](部署视图.md)
- [Runtime 架构](Runtime架构.md)
- [Designer 架构](Designer架构.md)
- [ADR-HY-007 服务能力与成熟度目录](ADR/ADR-HY-007-服务能力与成熟度目录.md)
- [ADR-HY-008 ProjectDocument 持久化契约](ADR/ADR-HY-008-ProjectDocument持久化契约.md)
- [ADR-HY-011 业务逻辑引擎定位与架构边界](ADR/ADR-HY-011-业务逻辑引擎定位与架构边界.md)
- GitHub Issue #1332、#1312

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-08-10 | 建立 V0.1～V1.0 能力—架构映射矩阵（#1332 交付物） | 架构负责人 | 项目负责人（待验收） |
