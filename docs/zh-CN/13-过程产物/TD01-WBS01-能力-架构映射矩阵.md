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
document_revision: "3.0"
product_baseline: V0.0.0.0
owner: architecture-owner
reviewers:
  - product-owner
  - software-design-owner
  - security-compliance-owner
approver: project-owner
approved_on: 2026-08-10
effective_on: 2026-08-10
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
| HY-ARCH-MAP-TD01-001 | 3.0 | 已生效 | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-08-10 | 2026-08-10 |
<!-- DOC-CONTROL:END -->

## 目的

把 V0.1～V1.0 已定版产品版本规划中的 **98 个 Functional Revision** 逐条映射到 HY-OD-002 V2.1 的系统分层、子系统与部署单元，形成「能力—架构」可追溯矩阵。回答每个修订在架构上由谁承担、运行在何处、事实归谁所有。作为 TD-01 WBS-01（#1332）的正式交付物，供 #1333/#1334/#1335 使用。

## 适用范围

适用于 V0.0 技术详细设计阶段的「Functional Revision → 已生效架构」逐修订复核与追溯，覆盖 V0.1～V1.0 全部 98 个定版 Functional Revision。本矩阵是**追溯矩阵（非正式规范正文）**，不定义新架构、不修改 HY-OD-002。

## 目标读者

项目负责人、产品负责人、架构负责人、软件设计、需求、测试与交付人员，以及参与 V0.0 下位设计和实现的 AI Agent。

## Authority 与输入

| 角色 | 文档 |
|---|---|
| 主 Authority | HY-OD-002 V2.1（已生效总体设计） |
| 主 Authority | 《Huayan V0.0～V1.0 产品版本规划（定版）》（SHA-256 `2f37ff42a5f1b3f9bdc166b38ea8f96eeb7b13595eabe7fc23beb318b5f00cf6`，第 4 章 98 个正式 `V0.x.n.0` Functional Revision；不含各阶段 `Vx.0.0` 基础版基线） |
| 补充 Input | HY-PROD-CAP-001 产品能力地图（11 能力域，仅补充，不作为 98 修订清单替代） |

## 列定义（17 字段）

| # | 列 | 含义 |
|---|---|---|
| 1 | Product Stage | 版本阶段（V0.1~V1.0） |
| 2 | Product Version | 正式功能修订版本号（V0.x.n.0 / V1.0.n.0） |
| 3 | Functional Revision | 正式功能修订名称（定版版本规划逐条） |
| 4 | Capability | 该修订形成的产品能力概括 |
| 5 | Architecture Layer | 逻辑分层（用户应用与UI / 应用与运行核心 / 领域与基础 / 外部边界 / 机器契约 / SDK与工具 / 部署与资产） |
| 6 | Subsystem / Engine | 子系统或引擎（Model Engine / 业务逻辑引擎 / ProjectDocument / Designer / Runtime） |
| 7 | Deployment Unit | 部署单元（Designer / Runtime / 13 服务） |
| 8 | Fact Owner | 事实所有权 |
| 9 | Runtime Responsibility | Runtime 侧运行责任 |
| 10 | Designer Responsibility | Designer 侧设计责任 |
| 11 | Security Boundary | 安全边界 |
| 12 | Persistence / Runtime Fact | 持久化或运行事实 |
| 13 | Upstream Contract | 上游契约 |
| 14 | Downstream Consumer | 下游消费方 |
| 15 | Gap | 明确描述（无则 N/A） |
| 16 | Gap Type | 承担者缺失 / 归属不清 / 扩展位缺失 / 契约缺失 / 无 |
| 17 | Evidence / Source | 依据来源 |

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

## 主追溯矩阵（98 个 Functional Revision，来自定版产品版本规划第 4 章）

> 每个 Functional Revision 严格来自 Authority 第 4 章 `#### V0.x.n.0：正式名称`（V0.1.1.0～V1.0.4.0，不含各阶段 `Vx.0.0` 基础版基线）；Functional Revision 列逐字保留定版名称，Capability 仅作产品能力概括，不替代/缩写/重命名。


### V0.1.0.0 工程管理基础版（6 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V0.1 | V0.1.1.0 | 工程创建与基础信息管理 | 创建正式工程与基础信息管理 | 用户应用与UI + 应用与运行核心 | Designer 工程编辑核心 | Designer | 工程事实（ProjectDocument 机器契约 ADR-HY-008） | 不直接装载可变 ProjectDocument | 创建工程、初始化 ProjectDocument、基础信息与版本管理 | 本地离线；写工程需授权与校验 | ProjectDocument | Schema/版本约束 | 后续版本 + 发布链 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.1 | V0.1.2.0 | 工程打开、保存、关闭与切换 | 工程会话生命周期（打开/保存/关闭/切换） | 用户应用与UI + 应用与运行核心 | Designer 工程编辑核心 | Designer | 工程事实 | 不直接装载可变 ProjectDocument | 打开/保存/关闭/切换、装载与校验 | 本地离线；读/写工程需授权与校验 | ProjectDocument | 编辑器 | 后续版本 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.1 | V0.1.3.0 | 工程安全保护与恢复 | 工程安全保护与受控恢复 | 用户应用与UI + 应用与运行核心 | Designer 工程编辑核心 | Designer | 工程事实 | 不直接装载可变 ProjectDocument | 异常恢复、删除与回收站、受控恢复 | 恢复授权 | 工程修订快照 | 编辑器 | 用户 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.1 | V0.1.4.0 | 工程模板创建、管理与实例化 | 工程模板创建、管理与实例化 | 用户应用与UI + 应用与运行核心 | Designer / asset 与模板 | Designer | 工程/资产事实 | — | 模板创建、管理、实例化 | 受控资产 | 工程修订 | 资产契约 ADR-HY-012 | 界面/模型设计 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.1 | V0.1.5.0 | 工程备份、副本与导入导出 | 工程备份、副本与导入导出 | 应用与运行核心 + 外部边界 | Designer 工程编辑核心 | Designer | 工程事实 | — | 备份、副本、导入导出、内容校验 | 内容校验与安全 | 工程修订 | Schema | 后续版本 | GAP：多格式导入导出语义收敛仍有后续任务 | 承担者缺失 | 定版版本规划；HY-OD-002 V2.1 |
| V0.1 | V0.1.6.0 | 工程发现、检索与快捷访问 | 工程发现、检索与快捷访问 | 用户应用与UI | Designer 工程浏览 | Designer | 工程事实 | — | 发现、检索、快捷访问 | 本地离线 | 工程元数据 | Schema | 编辑器 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |

### V0.2.0.0 模型设计基础版（9 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V0.2 | V0.2.1.0 | 模型定义与完整内容编辑 | 模型定义与完整内容编辑 | 领域与基础 + 机器契约 | Model Engine（ADR-HY-009） | Designer | 模型语义事实 | 消费受控模型投影 | 模型编辑、引用一致性 | 模型语义由 ADR-HY-009 裁决 | 模型定义 | Schema/模型契约 | 实例/拓扑/界面/运行时 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.2 | V0.2.2.0 | 模型组合、继承与受限覆盖 | 模型组合、继承与受限覆盖 | 领域与基础 + 机器契约 | Model Engine | Designer | 模型语义事实 | 消费模型投影 | 组合、继承、受限覆盖编辑 | 模型语义裁决 | 模型定义 | 模型契约 | 绑定/界面 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.2 | V0.2.3.0 | 模型版本发布、差异与审计 | 模型版本发布、差异与审计 | 机器契约 + 治理域 | Model Engine / version | Designer | 模型版本事实 | 版本化装载 | 版本发布、差异、审计 | 兼容契约 | 版本元数据 | 兼容策略 | 发布链 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.2 | V0.2.4.0 | 模型库组织、检索与生命周期治理 | 模型库组织、检索与生命周期治理 | 机器契约 + 部署与资产 | Model Engine / asset | Designer | 模型资产事实 | — | 模型库组织、检索、生命周期治理 | 受控资产 | 模型资产 | 资产契约 | 行业/跨工程 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.2 | V0.2.5.0 | 模型导入、导出与共享 | 模型导入、导出与共享 | 机器契约 + 外部边界 | Model Engine / asset | Designer | 模型资产事实 | — | 模型导入、导出、共享 | 受控资产/外部边界安全 | 模型资产 | 资产契约 | 跨工程/行业 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.2 | V0.2.6.0 | 模型实例创建、配置与批量数据交换 | 模型实例创建、配置与批量数据交换 | 领域与基础 + 应用与运行核心 | Model Engine / Designer | Designer | 模型实例事实 | 运行实例由 runtime.engine 建立 | 实例创建、配置、批量数据交换 | 受控工程写入 | 模型实例 | 模型定义 | 绑定/告警/界面 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.2 | V0.2.7.0 | 工业拓扑与实例生命周期管理 | 工业拓扑与实例生命周期管理 | 领域与基础 + 应用与运行核心 | Model Engine / Designer | Designer | 模型实例事实 | 运行拓扑由 runtime 投影 | 拓扑组织、实例生命周期 | 受控工程写入 | 模型实例/拓扑 | 模型定义 | 绑定/界面 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.2 | V0.2.8.0 | 实例模型版本升级与迁移 | 实例模型版本升级与迁移 | 机器契约 + 治理域 | Model Engine / version | Designer | 模型版本事实 | 版本化装载 | 实例模型版本升级、迁移 | 兼容契约 | 版本元数据 | 兼容策略 | 发布链 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.2 | V0.2.9.0 | 模型依赖、影响与工程一致性校验 | 模型依赖、影响与工程一致性校验 | 机器契约 + 应用与运行核心 | Model Engine / 校验 | Designer | 模型依赖事实 | — | 依赖检查、影响分析、一致性校验 | 模型语义裁决 | 模型依赖 | 模型契约 | 发布链 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |

### V0.3.0.0 界面组态基础版（17 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V0.3 | V0.3.1.0 | 组态工作区与画面管理 | 组态工作区与画面管理 | 用户应用与UI + 应用与运行核心 | Designer / QML 表现层 | Designer | 页面事实（ProjectDocument） | 运行呈现（Runtime Qt UI） | 画面/工作区管理 | 本地离线；UI 不深写工程 | 页面定义 | 模型/界面资产 | 发布链 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.3 | V0.3.2.0 | 画布基础编辑与对象操作 | 画布基础编辑与对象操作 | 用户应用与UI | Designer / QML 表现层 | Designer | 页面事实 | 运行呈现 | 画布编辑、对象操作 | 本地离线 | 页面定义 | 模型 | 发布链 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.3 | V0.3.3.0 | 画面模板、母版与跨画面复用 | 画面模板、母版与跨画面复用 | 用户应用与UI + 部署与资产 | Designer / asset | Designer | 界面资产事实 | — | 模板、母版、跨画面复用 | 受控资产 | 界面资产 | 资产契约 | 行业复用 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.3 | V0.3.4.0 | 工业图元与素材资产体系 | 工业图元与素材资产体系 | 用户应用与UI + 机器契约 | Designer / asset 与模板 | Designer | 组件/资产事实 | 运行呈现 | 图元设计、素材资产 | 受控组件 | 组件资产 | Kit 契约 | 界面复用 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.3 | V0.3.5.0 | 工业图元状态、主题与视觉体系 | 工业图元状态、主题与视觉体系 | 用户应用与UI | Designer / QML | Designer | 样式事实 | 运行呈现 | 图元状态、主题、视觉体系 | 本地离线 | 样式定义 | 契约 | 运行呈现 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.3 | V0.3.6.0 | 组态设计质量检查与现场可用性辅助 | 组态设计质量检查与现场可用性辅助 | 用户应用与UI + 机器契约 | Designer / 校验 | Designer | 校验事实 | — | 设计质量检查、可用性辅助 | 本地离线 | 页面定义 | Schema | 设计师 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.3 | V0.3.7.0 | 工业管道与连接编辑 | 工业管道与连接编辑 | 用户应用与UI + 应用与运行核心 | Designer / QML + runtime.binding（配置） | Designer | 绑定事实 | 运行绑定解析 | 管道与连接编辑 | 受控写回边界 | 绑定配置 | 模型 | runtime 呈现 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.3 | V0.3.8.0 | 页面导航、上下文与复合交互 | 页面导航、上下文与复合交互 | 用户应用与UI | Designer / QML | Designer | 页面事实 | 运行导航 | 导航、上下文、复合交互设计 | 本地离线 | 页面定义 | 模型 | 运行呈现 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.3 | V0.3.9.0 | 响应式布局与多终端交互适配 | 响应式布局与多终端交互适配 | 用户应用与UI | Designer / QML | Designer | 页面事实 | 运行呈现 | 响应式布局、多终端适配 | 本地离线 | 页面定义 | 契约 | 运行呈现 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.3 | V0.3.10.0 | 基础交互与数据可视化组件 | 基础交互与数据可视化组件 | 用户应用与UI | Designer / QML + runtime.monitor | Designer | 展示事实 | 运行呈现 | 交互/数据可视化组件设计 | 本地离线 | 页面定义 | 模型/历史 | 运行呈现 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.3 | V0.3.11.0 | 可扩展组件体系与标准接口 | 可扩展组件体系与标准接口 | 用户应用与UI + SDK | Designer / UI Adapter | Designer | 组件资产事实 | 运行呈现 | 组件扩展开发 | 受控组件 Adapter | 组件资产 | Kit 契约 ADR-HY-012 | 生态 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.3 | V0.3.12.0 | 动画与过渡编排 | 动画与过渡编排 | 用户应用与UI | Designer / QML | Designer | 页面事实 | 运行呈现 | 动画/过渡编排 | 本地离线 | 页面定义 | 契约 | 运行呈现 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.3 | V0.3.13.0 | 画面运行前预览与性能验证 | 画面运行前预览与性能验证 | 用户应用与UI | Designer / 仿真 | Designer | 预览事实 | — | 预览/性能验证 | 本地离线 | 页面定义 | 模型 | 设计师 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.3 | V0.3.14.0 | 画面发布与版本治理 | 画面发布与版本治理 | 用户应用与UI + 部署与资产 | Designer / package | Designer | 发布事实 | — | 发布准备、版本治理 | 受控发布 | 页面定义 | 发布链 | 发布链 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.3 | V0.3.15.0 | 组态资产依赖、影响与生命周期治理 | 组态资产依赖、影响与生命周期治理 | 机器契约 + 部署与资产 | Designer / asset | Designer | 界面资产事实 | — | 资产依赖、影响、生命周期治理 | 受控资产 | 界面资产 | 资产契约 | 行业复用 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.3 | V0.3.16.0 | 组态协同评审与草稿分支 | 组态协同评审与草稿分支 | 用户应用与UI + 治理域 | Designer / version | Designer | 界面版本事实 | 版本化装载 | 协同评审、草稿分支 | 兼容契约 | 页面定义 | 版本契约 | 发布链 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.3 | V0.3.17.0 | 国际化与区域格式适配 | 国际化与区域格式适配 | 用户应用与UI | Designer / QML | Designer | 本地化事实 | 运行呈现 | 多语言/区域格式编辑 | 本地离线 | 本地化 | 契约 | 运行呈现 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |

### V0.4.0.0 数据接入与绑定基础版（9 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V0.4 | V0.4.1.0 | 数据源、设备点位与发现维护 | 数据源、设备点位与发现维护 | 外部边界 + 应用与运行核心 | adapter.modbus/mqtt/opcua | adapter.modbus/mqtt/opcua | 数据源/质量事实 | 协议会话、设备发现、点位维护 | 适配配置 | 外部边界安全、最小权限 | 外部数据与质量 | 协议契约 | 绑定/告警/趋势 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.4 | V0.4.2.0 | 实时采集、数据质量与标准化 | 实时采集、数据质量与标准化 | 应用与运行核心 | runtime.binding | runtime.binding | 数据源事实 | 标准化映射、质量传播 | 标准化配置 | 外部边界 | 标准化数据 | 协议契约 | 绑定 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.4 | V0.4.3.0 | 模型属性绑定与数据适配 | 模型属性绑定与数据适配 | 应用与运行核心 + 领域与基础 | runtime.binding | runtime.binding | 绑定事实 | 绑定解析、求值、质量传播 | 绑定配置 | 受控写回边界 | 运行值（不写回工程定义） | 模型/协议 | runtime.engine/runtime.monitor | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.4 | V0.4.4.0 | 动态画面与安全双向绑定 | 动态画面与安全双向绑定 | 应用与运行核心 + 用户应用与UI | runtime.binding + Designer | runtime.binding + Designer | 绑定事实 | 绑定解析、安全双向写回 | 双向绑定设计 | 受控写回边界 | 运行值 | 模型/协议 | runtime 呈现 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.4 | V0.4.5.0 | 采集调度、订阅缓存与故障连续性 | 采集调度、订阅缓存与故障连续性 | 应用与运行核心 | runtime.binding / adapter.modbus/mqtt/opcua | runtime.binding | 采样事实 | 采样调度、订阅分发、故障连续性 | 策略配置 | 外部边界 | 采样数据 | 协议契约 | 绑定/趋势 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.4 | V0.4.6.0 | 数据接入监视与链路诊断 | 数据接入监视与链路诊断 | 应用与运行核心 | runtime.binding / runtime.monitor | runtime.monitor | 诊断事实 | 链路诊断、监视 | 诊断配置 | 诊断边界 | 诊断日志 | 协议契约 | 运维 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.4 | V0.4.7.0 | 数据适配器扩展与协议能力治理 | 数据适配器扩展与协议能力治理 | SDK 与工具 + 外部边界 | adapter.modbus/mqtt/opcua 扩展 | adapter.modbus/mqtt/opcua | 扩展契约事实 | 通过协议 Adapter 扩展 | 适配器扩展开发 | 受控扩展/外部边界 | 扩展契约 | 协议契约 | 生态 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.4 | V0.4.8.0 | 数据配置版本、审计与安全变更 | 数据配置版本、审计与安全变更 | 应用与运行核心 + 存储域 | runtime.binding / storage.history | runtime.binding | 校验事实 | 校验、审计 | 配置版本、审计、安全变更 | 审计边界 | 配置/审计记录 | 协议契约 | 绑定 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.4 | V0.4.9.0 | 数据配置协作、模板与跨工程复用 | 数据配置协作、模板与跨工程复用 | 应用与运行核心 + 部署与资产 | runtime.binding / asset | runtime.binding | 绑定资产事实 | — | 模板、协作、跨工程复用 | 受控资产 | 绑定资产 | 资产契约 | 行业复用 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |

### V0.5.0.0 基础运行与监控控制闭环（9 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V0.5 | V0.5.1.0 | 应用发布、Runtime加载与部署回退 | 应用发布、Runtime加载与部署回退 | 部署与资产 + 应用与运行核心 | deployment / Runtime | Runtime | 运行状态事实（与工程分离） | RuntimePackage 装载、部署回退 | 发布协调 | 部署授权、离线可运行 | 部署配置 | 发布链 | 现场 Runtime | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.5 | V0.5.2.0 | Runtime模型与数据链路运行 | Runtime模型与数据链路运行 | 应用与运行核心 + 领域与基础 | Runtime / runtime.engine | Runtime | 运行状态事实 | 模型/数据链路运行实例 | — | 运行状态与工程分离 | 运行状态 | 工程运行上下文 | 呈现 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.5 | V0.5.3.0 | Runtime画面运行与实时显示 | Runtime画面运行与实时显示 | 用户应用与UI + 应用与运行核心 | Runtime Qt UI / 前端投影 | Runtime | 运行状态事实 | 页面呈现、状态投影 | 画面/投影设计 | UI 不直连协议 | 运行状态 | 工程运行上下文 | 操作人员 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.5 | V0.5.4.0 | Runtime基础操作与控制闭环 | Runtime基础操作与控制闭环 | 应用与运行核心 + 外部边界 | runtime.engine + adapter.modbus/mqtt/opcua | Runtime + adapter.modbus/mqtt/opcua | 动作/命令事实 | Action→Command 受控管道、现场最终控制权归 PLC/DCS/SIS | 操作设计 | 现场最终控制权 | 命令/执行结果 | 业务逻辑 | 设备 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.5 | V0.5.5.0 | Runtime告警、事件与运行追溯 | Runtime告警、事件与运行追溯 | 应用与运行核心 | runtime.monitor | runtime.monitor | 告警/事件事实 | 告警产生/确认/清除、事件追溯 | 告警/事件配置 | 告警边界 | 告警/事件状态 | 绑定 | 操作人员/诊断 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.5 | V0.5.6.0 | Runtime趋势与短期历史 | Runtime趋势与短期历史 | 应用与运行核心 + 存储域 | runtime.monitor / storage.history | runtime.monitor + storage.history | 趋势/短期历史事实 | 实时趋势、短期历史写入查询 | 趋势配置 | 历史保留边界 | 短期历史/趋势 | binding/monitor | 诊断/审计 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.5 | V0.5.7.0 | Runtime运行健康与基础运维 | Runtime运行健康与基础运维 | 应用与运行核心 | runtime.monitor | runtime.monitor | 健康事实 | 健康探测、基础运维 | 健康配置 | 边界 | 健康状态 | binding | 诊断 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.5 | V0.5.8.0 | Runtime异常恢复与连续运行 | Runtime异常恢复与连续运行 | 应用与运行核心 | runtime.engine / Runtime | Runtime | 运行状态事实 | 异常恢复、连续运行 | — | 运行状态与工程分离 | 运行状态 | 工程运行上下文 | 呈现 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.5 | V0.5.9.0 | Runtime用户权限与本地安全 | Runtime用户权限与本地安全 | 应用与运行核心 + 安全合规 | Runtime / 本地安全 | Runtime | 本地安全事实 | 本地权限执行 | 权限配置 | 本地身份认证、最小权限 | 权限状态 | 安全需求 | 操作人员 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |

### V0.6.0.0 业务逻辑设计与执行基础版（18 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V0.6 | V0.6.1.0 | 模型行为设计与执行 | 模型行为设计与执行 | 领域与基础 + 应用与运行核心 | 业务逻辑引擎（ADR-HY-011）/ Designer | Designer | 业务逻辑定义事实 | 运行计划不可变投影 | 行为设计/校验/仿真 | 业务逻辑语义由 ADR-HY-011 | 业务逻辑定义 | 模型/事件/规则 | 发布链 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.6 | V0.6.2.0 | 跨模型业务流程编排与执行 | 跨模型业务流程编排与执行 | 应用与运行核心 | 业务逻辑引擎 / runtime.engine | runtime.engine | 业务逻辑运行实例事实 | 触发/条件/规则/动作/调度 | 跨对象业务设计 | 动作受控管道 | 运行实例（不写回工程） | 业务逻辑定义 | runtime.monitor/storage.history/审计 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.6 | V0.6.3.0 | 业务逻辑统一调试、仿真与自动化验证 | 业务逻辑统一调试、仿真与自动化验证 | 领域与基础 | 业务逻辑引擎 / 仿真 | Designer | 仿真事实 | — | 仿真、自动化验证 | 本地离线 | 仿真结果 | 业务逻辑定义 | 设计师 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.6 | V0.6.4.0 | 业务逻辑资产复用与模板化 | 业务逻辑资产复用与模板化 | 领域与基础 | 业务逻辑引擎 / asset | Designer | 逻辑资产事实 | — | 模板复用 | 受控资产 | 逻辑资产 | 资产契约 | 行业复用 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.6 | V0.6.5.0 | 业务逻辑运行监视与执行追踪 | 业务逻辑运行监视与执行追踪 | 应用与运行核心 | 业务逻辑引擎 / runtime.monitor | runtime.monitor | 执行追踪事实 | 执行监视、追踪 | 监视配置 | 边界 | 执行状态 | 业务逻辑定义 | Runtime 呈现 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.6 | V0.6.6.0 | 业务逻辑异常恢复与补偿 | 业务逻辑异常恢复与补偿 | 应用与运行核心 | runtime.engine | runtime.engine | 补偿事实 | 异常恢复、补偿 | — | 动作受控管道 | 补偿状态 | 业务逻辑定义 | monitor/历史 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.6 | V0.6.7.0 | 业务逻辑发布、版本切换与回退 | 业务逻辑发布、版本切换与回退 | 应用与运行核心 + 部署与资产 | 业务逻辑引擎 / package | Designer | 发布事实 | — | 发布准备、版本切换、回退 | 受控发布 | 业务逻辑定义 | 发布链 | Runtime | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.6 | V0.6.8.0 | 业务逻辑资产治理、依赖影响与安全变更 | 业务逻辑资产治理、依赖影响与安全变更 | 机器契约 + 治理域 | 业务逻辑引擎 / 校验 / version | Designer | 逻辑版本事实 | 版本化装载 | 治理、依赖影响、安全变更 | 兼容契约/审计边界 | 逻辑定义 | 兼容策略 | 发布链 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.6 | V0.6.9.0 | 业务参数与运行策略配置 | 业务参数与运行策略配置 | 应用与运行核心 | 业务逻辑引擎 / runtime.engine | runtime.engine | 策略事实 | 策略装载、执行 | 参数/策略配置 | 动作受控管道 | 策略定义 | 业务逻辑定义 | monitor | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.6 | V0.6.10.0 | 业务逻辑权限与人工干预控制 | 业务逻辑权限与人工干预控制 | 应用与运行核心 + 安全合规 | 业务逻辑引擎 / 本地安全 | runtime.engine | 干预事实 | 人工干预执行、权限校验 | 干预/权限配置 | 现场最终控制权/最小权限 | 干预记录 | 业务逻辑定义 | 操作人员 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.6 | V0.6.11.0 | 业务任务中心 | 业务任务中心 | 应用与运行核心 | runtime.engine | runtime.engine | 任务事实 | 任务调度、执行 | 任务中心设计 | 边界 | 任务状态 | 业务逻辑定义 | monitor | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.6 | V0.6.12.0 | 业务流程计划与事件触发调度 | 业务流程计划与事件触发调度 | 应用与运行核心 | runtime.engine | runtime.engine | 调度事实 | 计划、事件触发、调度 | — | 边界 | 调度状态 | 业务逻辑定义 | engine | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.6 | V0.6.13.0 | 告警联动与业务处置闭环 | 告警联动与业务处置闭环 | 应用与运行核心 | runtime.engine / runtime.monitor | runtime.engine | 处置事实 | 告警联动、处置执行 | 联动配置 | 告警边界 | 处置状态 | 业务逻辑定义 | monitor/设备 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.6 | V0.6.14.0 | 业务资源冲突与生产协调 | 业务资源冲突与生产协调 | 应用与运行核心 | runtime.engine | runtime.engine | 协调事实 | 冲突检测、生产协调 | — | 边界 | 协调状态 | 业务逻辑定义 | engine | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.6 | V0.6.15.0 | 业务运行统计与业务看板 | 业务运行统计与业务看板 | 应用与运行核心 + 用户应用与UI | runtime.monitor / Designer | runtime.monitor + Designer | 统计事实 | 统计投影 | 看板配置 | 边界 | 统计状态 | engine | Runtime 呈现 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.6 | V0.6.16.0 | 业务逻辑变更历史与审计中心 | 业务逻辑变更历史与审计中心 | 应用与运行核心 + 存储域 | runtime.monitor / storage.history | runtime.monitor + storage.history | 审计事实 | 审计写入 | 审计配置 | 审计边界 | 审计记录 | engine | 审计 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.6 | V0.6.17.0 | 业务逻辑协同评审与批注 | 业务逻辑协同评审与批注 | 用户应用与UI + 治理域 | Designer / version | Designer | 逻辑版本事实 | 版本化装载 | 协同评审、批注 | 兼容契约 | 逻辑定义 | 版本契约 | 发布链 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.6 | V0.6.18.0 | 业务逻辑文档与交付说明生成 | 业务逻辑文档与交付说明生成 | 用户应用与UI + 部署与资产 | Designer / package | Designer | 发布事实 | — | 文档/交付说明生成 | 受控发布 | 交付说明 | 发布链 | 交付 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |

### V0.7.0.0 现场应用构建与试点交付基础版（Alpha）（8 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V0.7 | V0.7.1.0 | 现场应用建站与交付工作区 | 现场应用建站与交付工作区 | 部署与资产 | deployment | deployment | 部署事实 | RuntimePackage 装载 | 建站、交付工作区 | 部署授权、离线可运行 | 部署配置 | 发布链 | 现场 Runtime | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.7 | V0.7.2.0 | 现场环境与设备映射配置 | 现场环境与设备映射配置 | 部署与资产 + 外部边界 | deployment / adapter.modbus/mqtt/opcua | deployment | 部署事实 | 协议会话映射 | 环境/设备映射配置 | 部署授权/外部边界 | 部署配置 | 发布链 | 现场 Runtime | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.7 | V0.7.3.0 | Runtime标准安装、服务化与部署检查 | Runtime标准安装、服务化与部署检查 | 部署与资产 | deployment / Runtime | deployment | 投运事实 | 投运装载、服务化 | 安装、部署检查 | 部署授权 | 投运状态 | 发布链 | 现场 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.7 | V0.7.4.0 | 现场联调、告警整定与投运 | 现场联调、告警整定与投运 | 部署与资产 + 应用与运行核心 | deployment / Runtime | Runtime | 投运事实 | 投运装载 | 联调、告警整定、投运 | 部署授权 | 投运状态 | 发布链 | 现场 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.7 | V0.7.5.0 | 现场配置差异与受控变更 | 现场配置差异与受控变更 | 部署与资产 + 治理域 | project / version | project | 配置事实 | — | 配置差异、受控变更 | 受控配置 | 配置 | 发布链 | 现场 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.7 | V0.7.6.0 | 离线弱网部署、升级补丁与安全回退 | 离线弱网部署、升级补丁与安全回退 | 部署与资产 + 安全合规 | deployment / 安全 | deployment | 恢复事实 | 恢复、安全回退 | 离线/弱网部署、补丁 | 恢复授权/安全边界 | 恢复状态 | 发布链 | 现场 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.7 | V0.7.7.0 | 现场备份恢复与整站快照 | 现场备份恢复与整站快照 | 部署与资产 | deployment / Runtime | deployment | 恢复事实 | 恢复 | 整站快照、备份恢复 | 恢复授权 | 恢复状态 | 发布链 | 现场 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.7 | V0.7.8.0 | 现场交付与验收交接 | 现场交付与验收交接 | 部署与资产 + 验证 | release | release | 验收事实 | — | 验收证据、交接 | 受控发布 | 验收/交接证据 | 发布链 | 交付/运维 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |

### V0.8.0.0 核心功能完整 Beta（11 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V0.8 | V0.8.1.0 | 多 Runtime 节点与集中部署管理 | 多 Runtime 节点与集中部署管理 | 部署与资产 + 运行核心 | Runtime / 多实例 | 多 Runtime | 多运行实例事实 | 多实例运行 | — | 隔离/故障域 | 运行状态 | 发布链 | 现场 | GAP：多 Runtime 目标能力尚无明确扩展位与独立部署裁决 | 扩展位缺失 | 定版版本规划；HY-OD-002 V2.1 |
| V0.8 | V0.8.2.0 | 多节点运行监控与数据事件汇聚 | 多节点运行监控与数据事件汇聚 | 应用与运行核心 | runtime.monitor | runtime.monitor | 汇聚事实 | 多节点监控、数据事件汇聚 | 监控配置 | 告警边界 | 汇聚状态 | binding/monitor | 运维 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.8 | V0.8.3.0 | 长期历史、存储分层与运行分析 | 长期历史、存储分层与运行分析 | 存储域 | storage.history | storage.history | 历史事实 | 历史查询/保留/分层 | 历史配置 | 保留边界 | 长期历史 | binding/monitor | 诊断/分析 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.8 | V0.8.4.0 | 统一告警与事件中心 | 统一告警与事件中心 | 应用与运行核心 | runtime.monitor | runtime.monitor | 告警/事件事实 | 统一告警生命周期 | 告警配置 | 告警边界 | 告警/事件 | 绑定 | 操作人员 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.8 | V0.8.5.0 | 报表与周期运行报告 | 报表与周期运行报告 | 应用与运行核心 + 用户应用与UI | runtime.monitor / Designer | runtime.monitor + Designer | 报告事实 | 报告生成 | 报告配置 | 边界 | 报告 | monitor | 运维/操作人员 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.8 | V0.8.6.0 | 集中身份、权限与审计 | 集中身份、权限与审计 | 进程装配 + 领域与基础 | 平台服务 | version/project 等（需裁决） | 身份/权限事实 | 受控授权 | 授权管理 | 身份认证、最小权限 | 身份/权限 | 安全需求 | 所有写操作 | GAP：集中身份权限事实所有权与独立服务归属尚需 ADR | 归属不清 | 定版版本规划；HY-OD-002 V2.1 |
| V0.8 | V0.8.7.0 | 应用包与行业应用生命周期管理 | 应用包与行业应用生命周期管理 | 进程装配 + 应用与运行核心 | project/asset/package | 工程域服务 | 应用事实 | 运行装载/生命周期 | 发布协调 | 受控发布 | 应用状态 | 发布链 | Runtime | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.8 | V0.8.8.0 | 北向数据与应用 API | 北向数据与应用 API | SDK 与工具 + 外部边界 | sdk | sdk | 公开契约事实 | 通过端口扩展 | 扩展开发 | 公开契约、受控扩展 | API 契约 | 契约 | 生态 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.8 | V0.8.9.0 | 扩展 SDK、统一插件框架与认证 | 扩展 SDK、统一插件框架与认证 | SDK 与工具 | sdk | sdk | SDK 事实 | — | 扩展开发 | 受控扩展 | SDK 契约 | 契约 | 生态 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.8 | V0.8.10.0 | 智能辅助引擎与设计辅助 | 智能辅助引擎与设计辅助 | SDK 与工具 + 领域与基础 | AI 辅助（受控） | 扩展边界 | AI 辅助事实 | — | AI 受校验/可审计/人工确认 | AI 不得绕过工程/控制边界 | AI 辅助证据 | 契约 | 用户 | GAP：AI 辅助仅目标/骨架，无独立架构承担者与安全边界裁决 | 承担者缺失 | 定版版本规划；HY-OD-002 V2.1 |
| V0.8 | V0.8.11.0 | 智能运行诊断与建议闭环 | 智能运行诊断与建议闭环 | SDK 与工具 + 应用与运行核心 | AI 辅助（受控） | 扩展边界 | AI 辅助事实 | — | AI 受校验/可审计/人工确认 | AI 不得绕过工程/控制边界 | AI 辅助证据 | 契约 | 运维 | GAP：智能运行诊断无独立架构承担者裁决 | 承担者缺失 | 定版版本规划；HY-OD-002 V2.1 |

### V0.9.0.0 工程化与生产候选版（RC）（7 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V0.9 | V0.9.1.0 | 标准产品安装与离线发行 | 标准产品安装与离线发行 | 部署与资产 | deployment | deployment | 发行事实 | 规模运行 | 安装、离线发行 | 离线可运行 | 发行配置 | 发布链 | 生产 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.9 | V0.9.2.0 | 控制面高可用与 Runtime 连续性 | 控制面高可用与 Runtime 连续性 | 部署与资产 + 运行核心 | 平台服务 / Runtime | 部署单元 | 高可用事实 | 恢复/回滚 | — | 故障域 | 恢复/回滚证据 | 质量预算 | 生产运行 | GAP：HA 目标能力无独立架构承担者与故障域 ADR | 承担者缺失 | 定版版本规划；HY-OD-002 V2.1 |
| V0.9 | V0.9.3.0 | 系统级备份恢复与灾难恢复 | 系统级备份恢复与灾难恢复 | 部署与资产 + 运行核心 | 平台服务 / Runtime | 部署单元 | 灾备事实 | 灾备恢复 | — | 故障域 | 灾备证据 | 质量预算 | 生产运行 | GAP：DR 目标能力无独立架构承担者 | 承担者缺失 | 定版版本规划；HY-OD-002 V2.1 |
| V0.9 | V0.9.4.0 | 可信通信、密钥与网络安全加固 | 可信通信、密钥与网络安全加固 | 安全合规 | 安全边界 | 各部署单元 | 安全事实 | 安全边界执行 | 安全设计 | 现场最终控制权 | 安全证据 | 安全需求 | 生产 | GAP：V0.9 安全加固是否需修改现有事实边界待 #1335 评估 | 归属不清 | 定版版本规划；HY-OD-002 V2.1 |
| V0.9 | V0.9.5.0 | 产品升级迁移与兼容矩阵 | 产品升级迁移与兼容矩阵 | 机器契约 + 治理域 | version / Model Engine | version | 兼容事实 | 版本化装载 | 兼容检查 | 兼容契约 | 版本/迁移 | 兼容策略 | 发布链 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.9 | V0.9.6.0 | 统一诊断与故障支持 | 统一诊断与故障支持 | 应用与运行核心 | runtime.monitor | runtime.monitor | 诊断事实 | 统一诊断 | 诊断配置 | 诊断边界 | 诊断日志 | binding/monitor | 运维 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.9 | V0.9.7.0 | 多站点规模部署与集中运维 | 多站点规模部署与集中运维 | 部署与资产 | 各部署单元 | 部署单元 | 部署事实 | 规模运行 | — | 隔离/故障域 | 规模证据 | 质量预算 | 生产 | GAP：规模部署与多 Runtime 承载待评估 | 扩展位缺失 | 定版版本规划；HY-OD-002 V2.1 |

### V1.0.0.0 标准化交付版 GA（4 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V1.0 | V1.0.1.0 | 正式产品发行与生命周期管理 | 正式产品发行与生命周期管理 | 部署与资产 + 版本发布 | release | release | 发布事实 | — | — | 受控发布 | 发布基线 | 质量预算 | 交付 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V1.0 | V1.0.2.0 | 标准行业模板与项目实施交付 | 标准行业模板与项目实施交付 | 部署与资产 | asset / Kit | asset | 资产事实（ADR-HY-012） | — | 资产使用 | 受控资产 | 资产 | 契约 | 行业 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V1.0 | V1.0.3.0 | 标准验收工具与交付证据 | 标准验收工具与交付证据 | 验证 + SDK 与工具 | tools | tools | 验证事实 | — | 实施/验收 | 受控工具 | 验证证据 | 质量预算 | 交付 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V1.0 | V1.0.4.0 | 正式公开契约与兼容政策 | 正式公开契约与兼容政策 | 机器契约 + 治理 | sdk / version | sdk + version | 公开契约事实 | — | 扩展开发 | 公开契约 | 契约 | 兼容策略 | 生态 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |

## 专项横向复核

> 同一事实不得有多个 Owner。

| 专项 | 复核结论 |
|---|---|
| ProjectDocument | 唯一 Owner：Designer 工程编辑核心 / Model Engine（ADR-HY-008/009）；Runtime 只消费受控投影，不写回工程。 |
| Designer | 工程/模型/界面/业务逻辑设计事实 Owner；运行侧由 Runtime 投影，职责无重叠。 |
| Runtime | 运行状态/运行实例事实 Owner（与工程分离）；不直接装载可变 ProjectDocument。 |
| Model Engine | 模型语义 Owner；ProjectDocument 机器契约（ADR-HY-008/009）。 |
| 统一业务逻辑引擎 | 业务逻辑语义与执行 Owner（ADR-HY-011）；Designer 定义 / runtime.engine 执行，单一 Owner。 |
| Adapter | 协议会话/外部边界事实 Owner；绑定归 runtime.binding，适配归 adapter.*，边界清晰。 |
| 界面组态 | Designer 设计 / Runtime 呈现，无重复 Owner。 |
| 数据与绑定 | runtime.binding 唯一 Owner（求值/质量/写回），adapter 只做协议映射。 |
| 告警/Event | runtime.monitor 唯一 Owner。 |
| 历史 | storage.history 唯一 Owner。 |
| 多 Runtime | 无明确 Owner/部署裁决 → GAP（扩展位缺失）。 |
| 集中管理 | 无独立服务归属 → GAP（归属不清）。 |
| 身份权限 | 无独立服务归属 → GAP（归属不清）。 |
| 智能辅助 | 无独立架构承担者与安全边界 → GAP（承担者缺失）。 |
| HA/DR | 无独立架构承担者与故障域 → GAP（承担者缺失）。 |
| Security | 安全边界横切；V0.9 安全加固是否需改边界 → GAP（归属不清）。 |
| 规模部署 | 与多 Runtime 承载重叠 → GAP（扩展位缺失）。 |
| 3D / Digital Twin reservation | 预留/扩展位，无独立部署单元与承担者，不占用版本能力行。 |

## GAP 清单（从 98 行矩阵重新汇总）

| # | Functional Revision | 版本 | Matrix row | GAP 类型 | 描述 | 建议去向 |
|---|---|---|---|---|---|---|
| GAP-01 | 工程备份、副本与导入导出 | V0.1.5.0 | V0.1.5.0 工程备份、副本与导入导出 行 | 承担者缺失 | 多格式导入导出语义收敛仍有后续任务 | #1334 |
| GAP-02 | 多 Runtime 节点与集中部署管理 | V0.8.1.0 | V0.8.1.0 多 Runtime 节点与集中部署管理 行 | 扩展位缺失 | 多 Runtime 目标能力尚无明确扩展位与独立部署裁决 | #1334 / #1335 |
| GAP-03 | 集中身份、权限与审计 | V0.8.6.0 | V0.8.6.0 集中身份、权限与审计 行 | 归属不清 | 集中身份权限事实所有权与独立服务归属尚需 ADR | #1334 / #1335 |
| GAP-04 | 智能辅助引擎与设计辅助 | V0.8.10.0 | V0.8.10.0 智能辅助引擎与设计辅助 行 | 承担者缺失 | AI 辅助仅目标/骨架，无独立架构承担者与安全边界裁决 | #1334 / #1335 |
| GAP-05 | 智能运行诊断与建议闭环 | V0.8.11.0 | V0.8.11.0 智能运行诊断与建议闭环 行 | 承担者缺失 | 智能运行诊断无独立架构承担者裁决 | #1334 / #1335 |
| GAP-06 | 控制面高可用与 Runtime 连续性 | V0.9.2.0 | V0.9.2.0 控制面高可用与 Runtime 连续性 行 | 承担者缺失 | HA 目标能力无独立架构承担者与故障域 ADR | #1334 / #1335 |
| GAP-07 | 系统级备份恢复与灾难恢复 | V0.9.3.0 | V0.9.3.0 系统级备份恢复与灾难恢复 行 | 承担者缺失 | DR 目标能力无独立架构承担者 | #1334 / #1335 |
| GAP-08 | 可信通信、密钥与网络安全加固 | V0.9.4.0 | V0.9.4.0 可信通信、密钥与网络安全加固 行 | 归属不清 | V0.9 安全加固是否需修改现有事实边界待 #1335 评估 | #1335 |
| GAP-09 | 多站点规模部署与集中运维 | V0.9.7.0 | V0.9.7.0 多站点规模部署与集中运维 行 | 扩展位缺失 | 规模部署与多 Runtime 承载待评估 | #1334 / #1335 |

## 机械覆盖校验（exact-set）

```text
V0.1  planned 6   / mapped 6
V0.2  planned 9   / mapped 9
V0.3  planned 17  / mapped 17
V0.4  planned 9   / mapped 9
V0.5  planned 9   / mapped 9
V0.6  planned 18  / mapped 18
V0.7  planned 8   / mapped 8
V0.8  planned 11  / mapped 11
V0.9  planned 7   / mapped 7
V1.0  planned 4   / mapped 4

TOTAL planned 98 / mapped 98
Authority SHA-256 verified = true (2f37ff42...)
authority_set == matrix_set : PASS
Missing = 0 / Extra = 0 / Renamed = 0 / Duplicate = 0
```

> 精确集合校验：构造 `authority_set = {(Product Version, Functional Revision)}` 与 `matrix_set`（同构），逐字比较 98 元素，集合相等；Matrix 中不含任何 `Vx.0.0` 阶段基线行。
## 3D / 数字孪生预留

V0.1~V1.0 定版版本规划中未含 3D/数字孪生正式交付。架构要求其预留与 2D 资产、模型、运行语义兼容，当前仅作为**预留/扩展位**（无独立部署单元或架构承担者），不占用版本能力行。归 #1335 评估与 ADR。

## 验收证据（#1332 Independent Acceptance）

1. ✅ Authority SHA-256 校验通过：`2f37ff42a5f1b3f9bdc166b38ea8f96eeb7b13595eabe7fc23beb318b5f00cf6`（冻结定版《Huayan V0.0～V1.0 产品版本规划（定版）》）。
2. ✅ 98 个正式 Functional Revision 严格机械提取自 Authority 第 4 章 `#### V0.x.n.0：正式名称`（V0.1.1.0～V1.0.4.0，剔除各阶段 `Vx.0.0` 基础版基线），未据能力地图/代码/旧 PR 重建或重命名。
3. ✅ **exact-set 机器校验**：`authority_set == matrix_set` PASS；Authority=98 / Matrix=98 / Missing=0 / Extra=0 / Renamed=0 / Duplicate=0；Matrix 不含任何 `Vx.0.0` 基线行。
4. ✅ 每 Stage 行数与 Authority 分布一致：V0.1=6 / V0.2=9 / V0.3=17 / V0.4=9 / V0.5=9 / V0.6=18 / V0.7=8 / V0.8=11 / V0.9=7 / V1.0=4（TOTAL=98）。
5. ✅ 每行 17 个字段完整（含 Product Stage / Product Version / Functional Revision 独立列），Functional Revision 列逐字保留定版名称。
6. ✅ 17 列架构映射基于 HY-OD-002 V2.1 已生效架构（Designer/Runtime/13 服务/Model Engine/业务逻辑引擎），未创造新架构；真正无承担者处进入 GAP。
7. ✅ 专项横向复核确认同一事实无多个 Owner。
8. ✅ GAP 清单从修正后 98 行重新汇总（9 项）并可追溯（正式 Product Version → Functional Revision → Matrix row → Gap → Gap Type → #1334/#1335）。
9. ✅ 标注 3D/多 Runtime/集中管理/身份权限/智能辅助/HA/DR/规模部署扩展位。
10. ✅ 文档门禁 `tools/docs/validate_docs.py` EXIT 0（V7.1）；`check_text_encoding.py` errors=0；`git diff --check` 通过。
11. ✅ 供 #1334/#1335 使用（不启动 #1333）。

## 约束与限制

- 本矩阵为追溯/分析交付物，不构成正式规范；不修改 HY-OD-002、不创造新架构。
- 已定版 Functional Revision 均映射到 HY-OD-002 V2.1 已生效架构；GAP 不在此解决。
- 动态评审证据进入 GitHub Issue/PR（#1332）。
- 本文档处于 **评审中**；经项目负责人验收通过后，在 PR 合并前切换为正式 effective 状态。

## 相关文档与追踪

- [HY-OD-002 总体设计与系统架构](../04-系统架构/README.md)
- [产品能力地图（HY-PROD-CAP-001）](../02-产品定义/产品能力地图.md)
- [逻辑视图](../04-系统架构/逻辑视图.md)
- [部署视图](../04-系统架构/部署视图.md)
- [Runtime 架构](../04-系统架构/Runtime架构.md)
- [Designer 架构](../04-系统架构/Designer架构.md)
- [ADR-HY-007 服务能力与成熟度目录](../04-系统架构/ADR/ADR-HY-007-服务能力与成熟度目录.md)
- [ADR-HY-008 ProjectDocument 持久化契约](../04-系统架构/ADR/ADR-HY-008-ProjectDocument持久化契约.md)
- [ADR-HY-011 业务逻辑引擎定位与架构边界](../04-系统架构/ADR/ADR-HY-011-业务逻辑引擎定位与架构边界.md)
- GitHub Issue #1332、#1312

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-08-10 | 建立 V0.1～V1.0 能力—架构映射矩阵（#1332 交付物） | 架构负责人 | 项目负责人（待验收） |
| 2.0 | 2026-08-10 | 重建为 98 个 Functional Revision 逐修订矩阵（17 字段/行）；修 lifecycle=评审中；清理结构；专项横向复核；GAP 重汇 | 架构负责人 | 项目负责人（待验收） |
| 3.0 | 2026-08-10 | 对齐冻结定版 Authority（SHA-256 `2f37ff42…`）：机械提取第 4 章 98 个正式 `V0.x.n.0` 修订重建前三列；按权威 98 修订重映射 17 列架构；exact-set 校验 `authority_set==matrix_set` PASS（Missing/Extra/Renamed/Duplicate=0）；GAP 重汇为 9 项；lifecycle 保持 in-review | 架构负责人 | 项目负责人（待验收） |
