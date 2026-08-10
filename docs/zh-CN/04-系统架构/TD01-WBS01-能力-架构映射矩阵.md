---
doc_id: HY-ARCH-MAP-TD01-001
title: V0.0 TD-01 WBS-01 能力—架构映射矩阵
locale: zh-CN
document_type: capability-architecture-traceability-matrix
source_role: derivative
normative_level: non-normative
generation_mode: manual
lifecycle_code: in-review
lifecycle: 评审中
implementation_scope: version-bound
document_revision: "2.0"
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
| HY-ARCH-MAP-TD01-001 | 2.0 | 评审中（待项目负责人验收） | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人（待验收） | — | 2026-08-10 |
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
| 主 Authority | 《Huayan V0.0～V1.0 产品版本规划（定版）》（98 Functional Revision） |
| 补充 Input | HY-PROD-CAP-001 产品能力地图（11 能力域，仅补充，不作为 98 修订清单替代） |

## 列定义（17 字段）

| # | 列 | 含义 |
|---|---|---|
| 1 | Product Stage | 版本阶段（V0.1~V1.0） |
| 2 | Product Version | 定版版本号（V0.x.0.0） |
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

## 主追溯矩阵（98 个 Functional Revision）

> 每个 Functional Revision 一行，保留正式名称；Capability 为概括，Functional Revision 列保留定版名称。

### V0.1.0.0 工程载体与工程生命周期（6 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V0.1 | V0.1.0.0 | 工程创建 | 创建新 Huayan 工程 | 用户应用与UI + 应用与运行核心 | ProjectDocument / Designer 工程编辑核心 | Designer | 工程事实（ProjectDocument 机器契约，ADR-HY-008） | 不直接装载可变 ProjectDocument | 创建工程、初始化 ProjectDocument | 本地离线；写工程需授权与校验 | ProjectDocument | Schema/版本约束 | 后续版本 + 发布链 | N/A | 无 | 定版版本规划；HY-OD-002 V2.1 |
| V0.1 | V0.1.0.0 | 工程打开 | 打开既有 Huayan 工程 | 用户应用与UI + 应用与运行核心 | ProjectDocument / Designer 工程编辑核心 | Designer | 工程事实 | 不直接装载可变 ProjectDocument | 打开工程、装载与校验 | 本地离线；读工程 | ProjectDocument | Schema/版本约束 | 编辑器/后续 | N/A | 无 | 定版版本规划 |
| V0.1 | V0.1.0.0 | 工程保存 | 保存工程编辑结果 | 用户应用与UI + 应用与运行核心 | ProjectDocument / Designer 工程编辑核心 | Designer | 工程事实 | — | 保存工程、持久化修订 | 写工程需授权与校验 | ProjectDocument | 编辑器 | 工程文件系统 | N/A | 无 | 定版版本规划 |
| V0.1 | V0.1.0.0 | 工程恢复 | 恢复工程历史/崩溃恢复 | 用户应用与UI + 应用与运行核心 | ProjectDocument / Designer | Designer | 工程事实 | — | 恢复、崩溃恢复入口 | 恢复授权 | 工程修订快照 | 编辑器 | 用户 | N/A | 无 | 定版版本规划 |
| V0.1 | V0.1.0.0 | 工程组织与模板化 | 工程分层组织、模板实例化 | 用户应用与UI + 应用与运行核心 | Designer / 资产与模板 | Designer | 工程/资产事实 | — | 模板实例化、组织 | 受控资产 | 工程修订 | 资产契约（ADR-HY-012） | 界面/模型设计 | N/A | 无 | 定版版本规划 |
| V0.1 | V0.1.0.0 | 工程治理 | 工程导入导出与治理 | 应用与运行核心 + 外部边界 | Designer / 工程编辑核心 | Designer | 工程事实 | — | 导入导出、内容校验 | 内容校验与安全 | 工程修订 | Schema | 后续版本 | GAP：多格式导入导出语义收敛仍有后续任务 | 承担者缺失 | 定版版本规划 |

### V0.2.0.0 工业对象模型设计（9 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V0.2 | V0.2.0.0 | 定义工业对象模型 | 定义模型结构 | 领域与基础 + 机器契约 | Model Engine（ADR-HY-009） | Designer | 模型语义事实 | 消费受控模型投影 | 模型编辑、引用一致性 | 模型语义由 ADR-HY-009 裁决 | 模型定义 | Schema/模型契约 | 实例/拓扑/界面/运行时 | N/A | 无 | 定版版本规划；HY-OD-002 模型体系 |
| V0.2 | V0.2.0.0 | 模型属性定义 | 定义属性与类型 | 领域与基础 + 机器契约 | Model Engine | Designer | 模型语义事实 | 消费模型投影 | 属性编辑 | 模型语义裁决 | 模型定义 | 模型契约 | 绑定/界面 | N/A | 无 | 定版版本规划 |
| V0.2 | V0.2.0.0 | 模型关系定义 | 定义对象关系 | 领域与基础 | Model Engine | Designer | 模型语义事实 | 消费模型投影 | 关系编辑 | 模型语义裁决 | 模型定义 | 模型契约 | 拓扑/实例 | N/A | 无 | 定版版本规划 |
| V0.2 | V0.2.0.0 | 模型行为声明 | 声明设备行为（预定义） | 领域与基础 | 业务逻辑引擎（ADR-HY-011） | Designer | 业务逻辑定义事实 | 运行计划投影 | 行为声明 | 业务逻辑语义裁决 | 业务逻辑定义 | 模型/事件 | 发布链 | N/A | 无 | 定版版本规划 |
| V0.2 | V0.2.0.0 | 创建模型实例 | 实例化模型 | 领域与基础 + 应用与运行核心 | Model Engine / Designer | Designer | 模型实例事实 | 运行实例由 runtime.engine 建立 | 实例编辑 | 受控工程写入 | 模型实例 | 模型定义 | 绑定/告警/界面 | N/A | 无 | 定版版本规划 |
| V0.2 | V0.2.0.0 | 组织工业拓扑 | 组织对象拓扑 | 领域与基础 + 应用与运行核心 | Model Engine / Designer | Designer | 模型实例事实 | 运行拓扑由 runtime 投影 | 拓扑组织 | 受控工程写入 | 模型实例/拓扑 | 模型定义 | 绑定/界面 | N/A | 无 | 定版版本规划 |
| V0.2 | V0.2.0.0 | 模型版本管理 | 模型版本管理 | 机器契约 + 治理域 | Model Engine / version | Designer | 模型版本事实 | 版本化装载 | 版本管理 | 兼容契约 | 版本元数据 | 兼容策略 | 发布链 | N/A | 无 | 定版版本规划 |
| V0.2 | V0.2.0.0 | 模型依赖管理 | 模型依赖与引用一致性 | 机器契约 | Model Engine / version | Designer | 模型依赖事实 | 版本化装载 | 依赖检查 | 兼容契约 | 模型依赖 | 模型契约 | 发布链 | N/A | 无 | 定版版本规划 |
| V0.2 | V0.2.0.0 | 模型资产化 | 模型作为可复用资产 | 机器契约 + 部署与资产 | Model Engine / asset | Designer | 模型资产事实 | — | 资产化、复用 | 受控资产 | 模型资产 | 资产契约 | 行业/跨工程 | N/A | 无 | 定版版本规划 |

### V0.3.0.0 界面组态（17 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V0.3 | V0.3.0.0 | 画面创建 | 创建工业应用画面 | 用户应用与UI + 应用与运行核心 | Designer / QML 表现层 | Designer | 页面事实（ProjectDocument） | 运行呈现（Runtime Qt UI） | 画面编辑 | 本地离线；UI 不深写工程 | 页面定义 | 模型/界面资产 | 发布链 | N/A | 无 | 定版版本规划 |
| V0.3 | V0.3.0.0 | 画布布局 | 画布与布局编辑 | 用户应用与UI | Designer / QML 表现层 | Designer | 页面事实 | 运行呈现 | 布局编辑 | 本地离线 | 页面定义 | 模型 | 发布链 | N/A | 无 | 定版版本规划 |
| V0.3 | V0.3.0.0 | 控件绑定 | 控件到模型属性绑定 | 用户应用与UI + 应用与运行核心 | Designer / runtime.binding（配置） | Designer | 绑定事实 | 运行绑定解析 | 绑定设计 | 受控写回边界 | 绑定配置 | 模型 | runtime 呈现 | N/A | 无 | 定版版本规划 |
| V0.3 | V0.3.0.0 | 工业图元库 | 内置工业图元 | 用户应用与UI + 机器契约 | Designer / 资产与模板 | Designer | 组件/资产事实 | 运行呈现 | 图元设计 | 受控组件 | 组件资产 | Kit 契约 | 界面复用 | N/A | 无 | 定版版本规划 |
| V0.3 | V0.3.0.0 | 可扩展组件 | 组件扩展机制 | 用户应用与UI + SDK | Designer / UI Adapter | Designer | 组件资产事实 | 运行呈现 | 组件扩展开发 | 受控组件 Adapter | 组件资产 | Kit 契约（ADR-HY-012） | 生态 | N/A | 无 | 定版版本规划 |
| V0.3 | V0.3.0.0 | 界面资产化 | 界面资产可复用 | 用户应用与UI + 部署与资产 | Designer / asset | Designer | 界面资产事实 | — | 资产化 | 受控资产 | 界面资产 | 资产契约 | 行业复用 | N/A | 无 | 定版版本规划 |
| V0.3 | V0.3.0.0 | 画面导航 | 画面间导航 | 用户应用与UI | Designer / QML | Designer | 页面事实 | 运行导航 | 导航设计 | 本地离线 | 页面定义 | 模型 | 运行呈现 | N/A | 无 | 定版版本规划 |
| V0.3 | V0.3.0.0 | 样式主题 | 统一样式主题 | 用户应用与UI | Designer / QML | Designer | 样式事实 | 运行呈现 | 主题设计 | 本地离线 | 样式定义 | 契约 | 运行呈现 | N/A | 无 | 定版版本规划 |
| V0.3 | V0.3.0.0 | 多语言 | 界面多语言 | 用户应用与UI | Designer / QML | Designer | 本地化事实 | 运行呈现 | 多语言编辑 | 本地离线 | 本地化 | 契约 | 运行呈现 | N/A | 无 | 定版版本规划 |
| V0.3 | V0.3.0.0 | 数据展示控件 | 数据/趋势展示控件 | 用户应用与UI | Designer / QML + runtime.monitor | Designer | 展示事实 | 运行呈现 | 控件设计 | 本地离线 | 页面定义 | 模型/历史 | 运行呈现 | N/A | 无 | 定版版本规划 |
| V0.3 | V0.3.0.0 | 告警展示控件 | 告警列表/状态展示 | 用户应用与UI | Designer / QML + runtime.monitor | Designer | 告警展示事实 | 运行告警呈现 | 告警控件设计 | 告警边界 | 页面定义 | 告警 | 操作人员 | N/A | 无 | 定版版本规划 |
| V0.3 | V0.3.0.0 | 脚本交互 | 界面脚本/交互 | 用户应用与UI + 应用与运行核心 | Designer / QML + 业务逻辑引擎 | Designer | 交互事实 | 运行交互执行 | 交互设计 | 动作受控管道 | 交互定义 | 模型 | 运行呈现 | N/A | 无 | 定版版本规划 |
| V0.3 | V0.3.0.0 | 界面预览 | 界面设计预览 | 用户应用与UI | Designer / 仿真 | Designer | 预览事实 | — | 预览/仿真 | 本地离线 | 页面定义 | 模型 | 设计师 | N/A | 无 | 定版版本规划 |
| V0.3 | V0.3.0.0 | 界面校验 | 界面一致性校验 | 用户应用与UI + 机器契约 | Designer / 校验 | Designer | 校验事实 | — | 校验 | 本地离线 | 页面定义 | Schema | 设计师 | N/A | 无 | 定版版本规划 |
| V0.3 | V0.3.0.0 | 页面版本管理 | 界面版本与复用 | 机器契约 + 治理域 | Designer / version | Designer | 界面版本事实 | 版本化装载 | 版本管理 | 兼容契约 | 页面定义 | 版本契约 | 发布链 | N/A | 无 | 定版版本规划 |
| V0.3 | V0.3.0.0 | 界面发布准备 | 界面打包发布准备 | 用户应用与UI + 部署与资产 | Designer / package | Designer | 发布事实 | — | 发布准备 | 受控发布 | 页面定义 | 发布链 | 发布链 | N/A | 无 | 定版版本规划 |
| V0.3 | V0.3.0.0 | 界面联动预览 | 多画面联动预览 | 用户应用与UI | Designer / 仿真 | Designer | 预览事实 | — | 联动预览 | 本地离线 | 页面定义 | 模型 | 设计师 | N/A | 无 | 定版版本规划 |

### V0.4.0.0 数据接入与绑定（9 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V0.4 | V0.4.0.0 | 协议点位接入 | 协议点位标准化接入 | 外部边界 + 应用与运行核心 | adapter.modbus/mqtt/opcua | adapter.* | 数据源/质量事实 | 协议会话、时间/质量/错误映射 | 适配配置 | 外部边界安全、最小权限 | 外部数据与质量 | 协议契约 | 绑定/告警/趋势 | N/A | 无 | 定版版本规划 |
| V0.4 | V0.4.0.0 | 点位标准化 | 点位名称/单位标准化 | 应用与运行核心 | runtime.binding | runtime.binding | 数据源事实 | 标准化映射 | 标准化配置 | 外部边界 | 标准化数据 | 协议契约 | 绑定 | N/A | 无 | 定版版本规划 |
| V0.4 | V0.4.0.0 | 质量处理 | 数据质量分级处理 | 应用与运行核心 | runtime.binding | runtime.binding | 质量事实 | 质量传播/降级 | 质量规则配置 | 外部边界 | 质量状态 | 协议契约 | 告警/趋势 | N/A | 无 | 定版版本规划 |
| V0.4 | V0.4.0.0 | 数据绑定 | 数据绑定到模型属性 | 应用与运行核心 + 领域与基础 | runtime.binding | runtime.binding | 绑定事实 | 绑定解析、求值、质量传播 | 绑定配置 | 受控写回边界 | 运行值（不写回工程定义） | 模型/协议 | engine/monitor | N/A | 无 | 定版版本规划 |
| V0.4 | V0.4.0.0 | 地址映射 | 外部地址映射 | 应用与运行核心 | runtime.binding | runtime.binding | 地址事实 | 地址解析 | 映射配置 | 外部边界 | 地址映射 | 协议契约 | 绑定 | N/A | 无 | 定版版本规划 |
| V0.4 | V0.4.0.0 | 采样/刷新策略 | 数据采样与刷新 | 应用与运行核心 | runtime.binding / adapter | runtime.binding | 采样事实 | 采样调度 | 策略配置 | 外部边界 | 采样数据 | 协议契约 | 绑定/趋势 | N/A | 无 | 定版版本规划 |
| V0.4 | V0.4.0.0 | 数据订阅 | 数据订阅与推送 | 应用与运行核心 | runtime.binding | runtime.binding | 订阅事实 | 订阅分发 | 订阅配置 | 外部边界 | 运行值 | 绑定 | engine/monitor | N/A | 无 | 定版版本规划 |
| V0.4 | V0.4.0.0 | 数据校验 | 接入数据校验 | 应用与运行核心 | runtime.binding | runtime.binding | 校验事实 | 校验 | 校验配置 | 外部边界 | 校验结果 | 协议契约 | 绑定 | N/A | 无 | 定版版本规划 |
| V0.4 | V0.4.0.0 | 写回映射 | 受控写回映射 | 应用与运行核心 + 外部边界 | runtime.binding + adapter | runtime.binding + adapter | 命令事实 | Action→Command 受控管道、外部拒绝 | 写回配置 | 现场最终控制权归 PLC/DCS/SIS | 命令/执行结果 | 业务逻辑 | 设备 | N/A | 无 | 定版版本规划 |

### V0.5.0.0 基础运行与监控控制闭环（9 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V0.5 | V0.5.0.0 | 实时显示 | 实时数据/状态显示 | 用户应用与UI + 应用与运行核心 | Runtime Qt UI / 前端投影 | Runtime | 运行状态事实（与工程分离） | 页面呈现、状态投影 | 画面/投影设计 | UI 不直连协议 | 运行状态 | 工程运行上下文 | 操作人员 | N/A | 无 | 定版版本规划 |
| V0.5 | V0.5.0.0 | 事件记录 | 事件记录 | 应用与运行核心 + 存储域 | runtime.monitor / storage.history | runtime.monitor + history | 事件事实 | 事件写入 | 事件配置 | 历史保留边界 | 事件 | binding/monitor | 审计 | N/A | 无 | 定版版本规划 |
| V0.5 | V0.5.0.0 | 趋势记录 | 实时/历史趋势 | 应用与运行核心 + 存储域 | runtime.monitor / storage.history | runtime.monitor + history | 趋势/历史事实 | 实时趋势、历史写入查询 | 趋势配置 | 历史保留边界 | 历史/趋势 | binding/monitor | 诊断/审计 | N/A | 无 | 定版版本规划 |
| V0.5 | V0.5.0.0 | 告警产生 | 告警产生/确认/清除 | 应用与运行核心 | runtime.monitor | runtime.monitor | 告警生命周期事实 | 告警产生/确认/清除 | 告警配置 | 告警边界 | 告警状态 | 绑定 | 操作人员/诊断 | N/A | 无 | 定版版本规划 |
| V0.5 | V0.5.0.0 | 基础现场操作 | 安全边界内基础操作 | 应用与运行核心 + 外部边界 | runtime.engine + adapter | Runtime + adapter | 动作/命令事实 | Action→Command 受控管道 | 操作设计 | 现场最终控制权 | 命令/执行结果 | 业务逻辑 | 设备 | N/A | 无 | 定版版本规划 |
| V0.5 | V0.5.0.0 | 运行状态管理 | 运行快照/状态管理 | 应用与运行核心 | Runtime / runtime.engine | Runtime | 运行状态事实 | 运行实例管理 | — | 运行状态与工程分离 | 运行状态 | 工程运行上下文 | 呈现 | N/A | 无 | 定版版本规划 |
| V0.5 | V0.5.0.0 | 报警列表 | 告警列表聚合 | 应用与运行核心 | runtime.monitor | monitor | 告警事实 | 告警列表 | 告警配置 | 告警边界 | 告警状态 | 绑定 | 操作人员 | N/A | 无 | 定版版本规划 |
| V0.5 | V0.5.0.0 | 数据健康 | 数据健康/连接状态 | 应用与运行核心 | runtime.monitor | monitor | 健康事实 | 健康探测 | 健康配置 | 边界 | 健康状态 | binding | 诊断 | N/A | 无 | 定版版本规划 |
| V0.5 | V0.5.0.0 | 控制操作日志 | 操作日志 | 应用与运行核心 + 存储域 | runtime.monitor / storage.history | monitor + history | 操作事实 | 操作审计写入 | 操作配置 | 审计边界 | 操作日志 | 命令管道 | 审计 | N/A | 无 | 定版版本规划 |

### V0.6.0.0 业务逻辑设计与执行（18 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V0.6 | V0.6.0.0 | 模型行为定义 | 定义设备如何工作 | 领域与基础 + 应用与运行核心 | 业务逻辑引擎（ADR-HY-011）/ Designer | Designer | 业务逻辑定义事实 | 运行计划不可变投影 | 行为设计/校验/仿真 | 业务逻辑语义由 ADR-HY-011 | 业务逻辑定义 | 模型/事件/规则 | 发布链 | N/A | 无 | 定版版本规划 |
| V0.6 | V0.6.0.0 | 跨模型业务流程 | 多对象协同业务流程 | 应用与运行核心 | 业务逻辑引擎 / runtime.engine | runtime.engine | 业务逻辑运行实例事实 | 触发/条件/规则/动作/调度 | 跨对象业务设计 | 动作受控管道 | 运行实例（不写回工程） | 业务逻辑定义 | monitor/history/audit | N/A | 无 | 定版版本规划 |
| V0.6 | V0.6.0.0 | 逻辑编辑 | 业务逻辑可视化编辑 | 领域与基础 + 应用与运行核心 | 业务逻辑引擎 / Designer | Designer | 业务逻辑定义事实 | 运行计划投影 | 逻辑编辑 | 业务逻辑语义裁决 | 业务逻辑定义 | 模型 | 发布链 | N/A | 无 | 定版版本规划 |
| V0.6 | V0.6.0.0 | 规则定义 | 触发/条件/规则 | 应用与运行核心 | 业务逻辑引擎 | Designer | 规则事实 | 规则求值 | 规则编辑 | 动作受控管道 | 规则定义 | 模型/事件 | engine | N/A | 无 | 定版版本规划 |
| V0.6 | V0.6.0.0 | 动作定义 | 受控动作定义 | 应用与运行核心 + 外部边界 | 业务逻辑引擎 / adapter | Designer | 动作事实 | Action→Command | 动作编辑 | 现场最终控制权 | 动作定义 | 规则 | 设备 | N/A | 无 | 定版版本规划 |
| V0.6 | V0.6.0.0 | 状态机 | 对象状态机 | 应用与运行核心 | 业务逻辑引擎 / runtime.engine | runtime.engine | 状态事实 | 状态转移 | 状态机编辑 | 业务逻辑语义 | 状态定义 | 模型 | monitor | N/A | 无 | 定版版本规划 |
| V0.6 | V0.6.0.0 | 事件驱动 | 事件驱动逻辑 | 应用与运行核心 | 业务逻辑引擎 / runtime.engine | runtime.engine | 事件事实 | 事件触发 | 事件定义 | 业务逻辑语义 | 事件定义 | 绑定 | engine | N/A | 无 | 定版版本规划 |
| V0.6 | V0.6.0.0 | 逻辑仿真 | 业务逻辑仿真 | 领域与基础 | 业务逻辑引擎 / 仿真 | Designer | 仿真事实 | — | 仿真 | 本地离线 | 仿真结果 | 业务逻辑定义 | 设计师 | N/A | 无 | 定版版本规划 |
| V0.6 | V0.6.0.0 | 逻辑校验 | 业务逻辑一致性校验 | 领域与基础 + 机器契约 | 业务逻辑引擎 / 校验 | Designer | 校验事实 | — | 校验 | 业务逻辑语义 | 校验结果 | Schema | 设计师 | N/A | 无 | 定版版本规划 |
| V0.6 | V0.6.0.0 | 逻辑发布 | 业务逻辑打包发布 | 应用与运行核心 + 部署与资产 | 业务逻辑引擎 / package | Designer | 发布事实 | — | 发布准备 | 受控发布 | 业务逻辑定义 | 发布链 | Runtime | N/A | 无 | 定版版本规划 |
| V0.6 | V0.6.0.0 | 逻辑执行 | 业务逻辑运行执行 | 应用与运行核心 | 业务逻辑引擎 / runtime.engine | runtime.engine | 业务逻辑运行事实 | 执行 | — | 动作受控管道 | 运行实例 | 业务逻辑定义 | monitor/history | N/A | 无 | 定版版本规划 |
| V0.6 | V0.6.0.0 | 调度 | 业务逻辑调度 | 应用与运行核心 | runtime.engine | runtime.engine | 调度事实 | 调度 | — | 边界 | 调度状态 | 业务逻辑定义 | engine | N/A | 无 | 定版版本规划 |
| V0.6 | V0.6.0.0 | 逻辑调试 | 业务逻辑运行调试 | 应用与运行核心 | runtime.engine / Designer | Runtime + Designer | 调试事实 | 调试会话 | 联机调试 | 受控联机 | 运行状态 | 业务逻辑定义 | 设计师 | N/A | 无 | 定版版本规划 |
| V0.6 | V0.6.0.0 | 逻辑审计 | 业务逻辑运行审计 | 应用与运行核心 + 存储域 | runtime.monitor / storage.history | monitor + history | 审计事实 | 审计写入 | 审计配置 | 审计边界 | 审计记录 | engine | 审计 | N/A | 无 | 定版版本规划 |
| V0.6 | V0.6.0.0 | 逻辑状态投影 | 业务逻辑状态投影到界面 | 用户应用与UI + 应用与运行核心 | runtime.monitor | monitor | 状态事实 | 状态投影 | 界面设计 | 边界 | 状态 | engine | Runtime 呈现 | N/A | 无 | 定版版本规划 |
| V0.6 | V0.6.0.0 | 逻辑版本管理 | 业务逻辑版本 | 机器契约 + 治理域 | 业务逻辑引擎 / version | Designer | 逻辑版本事实 | 版本化装载 | 版本管理 | 兼容契约 | 逻辑定义 | 兼容策略 | 发布链 | N/A | 无 | 定版版本规划 |
| V0.6 | V0.6.0.0 | 逻辑模板复用 | 业务逻辑模板复用 | 领域与基础 | 业务逻辑引擎 / asset | Designer | 逻辑资产事实 | — | 模板复用 | 受控资产 | 逻辑资产 | 资产契约 | 行业复用 | N/A | 无 | 定版版本规划 |
| V0.6 | V0.6.0.0 | 逻辑联机调试 | 逻辑与现场联机调试 | 应用与运行核心 + 外部边界 | runtime.engine / adapter | Runtime + adapter | 联机事实 | 联机调试、受控写回 | 联机配置 | 现场最终控制权 | 联机状态 | 业务逻辑定义 | 设备 | N/A | 无 | 定版版本规划 |

### V0.7.0.0 现场应用构建与试点交付基础版（Alpha）（8 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V0.7 | V0.7.0.0 | 现场实施 | 现场实施/调试 | 部署与资产 + 外部边界 | deployment / package | deployment | 部署事实（ADR-HY-007） | RuntimePackage 装载 | 实施协调 | 部署授权、离线可运行 | 部署配置 | 发布链 | 现场 Runtime | N/A | 无 | 定版版本规划 |
| V0.7 | V0.7.0.0 | 现场部署 | 现场部署 | 部署与资产 | deployment | deployment | 部署事实 | 部署执行 | 部署配置 | 部署授权 | 部署配置 | 发布链 | Runtime | N/A | 无 | 定版版本规划 |
| V0.7 | V0.7.0.0 | 现场投运 | 现场投运 | 部署与资产 + 应用与运行核心 | deployment / runtime | Runtime | 投运事实 | 投运装载 | 投运协调 | 部署授权 | 投运状态 | 发布链 | 现场 | N/A | 无 | 定版版本规划 |
| V0.7 | V0.7.0.0 | 现场恢复 | 现场恢复 | 部署与资产 | deployment / runtime | deployment | 恢复事实 | 恢复 | — | 恢复授权 | 恢复状态 | 发布链 | 现场 | N/A | 无 | 定版版本规划 |
| V0.7 | V0.7.0.0 | 试点验收 | 试点验收 | 部署与资产 + 验证 | release | release | 验收事实 | — | 验收证据 | 受控发布 | 验收证据 | 发布链 | 交付 | N/A | 无 | 定版版本规划 |
| V0.7 | V0.7.0.0 | 试点交接 | 试点交接 | 部署与资产 + 验证 | release | release | 交接事实 | — | 交接证据 | 受控发布 | 交接证据 | 发布链 | 运维 | N/A | 无 | 定版版本规划 |
| V0.7 | V0.7.0.0 | 现场日志收集 | 现场日志/诊断收集 | 应用与运行核心 | runtime.monitor | monitor | 诊断事实 | 日志收集 | 诊断配置 | 诊断边界 | 诊断日志 | binding/monitor | 运维 | N/A | 无 | 定版版本规划 |
| V0.7 | V0.7.0.0 | 试点配置管理 | 试点现场配置管理 | 部署与资产 + 治理域 | project / version | project | 配置事实 | — | 配置管理 | 受控配置 | 配置 | 发布链 | 现场 | N/A | 无 | 定版版本规划 |

### V0.8.0.0 核心功能完整 Beta（11 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V0.8 | V0.8.0.0 | 多 Runtime | 多 Runtime 运行 | 部署与资产 + 运行核心 | Runtime / 多实例 | 多 Runtime | 多运行实例事实 | 多实例运行 | — | 隔离/故障域 | 运行状态 | 发布链 | 现场 | GAP：多 Runtime 目标能力尚无明确扩展位与独立部署裁决 | 扩展位缺失 | 定版版本规划 |
| V0.8 | V0.8.0.0 | 长期历史 | 长期历史存储查询 | 存储域 | storage.history | history | 历史事实 | 历史查询/保留 | 历史配置 | 保留边界 | 长期历史 | binding/monitor | 诊断/分析 | N/A | 无 | 定版版本规划 |
| V0.8 | V0.8.0.0 | 统一告警与事件 | 统一告警与事件 | 应用与运行核心 | runtime.monitor | monitor | 告警/事件事实 | 统一告警生命周期 | 告警配置 | 告警边界 | 告警/事件 | 绑定 | 操作人员 | N/A | 无 | 定版版本规划 |
| V0.8 | V0.8.0.0 | 集中身份权限 | 集中身份认证与权限 | 进程装配 + 领域与基础 | 平台服务 | version/project 等（需裁决） | 身份/权限事实 | 受控授权 | 授权管理 | 身份认证、最小权限 | 身份/权限 | 安全需求 | 所有写操作 | GAP：集中身份权限事实所有权与独立服务归属尚需 ADR | 归属不清 | 定版版本规划 |
| V0.8 | V0.8.0.0 | 应用生命周期 | 应用部署/生命周期管理 | 进程装配 + 应用与运行核心 | project/asset/package | 工程域服务 | 应用事实 | 运行装载/生命周期 | 发布协调 | 受控发布 | 应用状态 | 发布链 | Runtime | N/A | 无 | 定版版本规划 |
| V0.8 | V0.8.0.0 | 开放 API | 开放 API | SDK 与工具 + 外部边界 | sdk | sdk | 公开契约事实 | 通过端口扩展 | 扩展开发 | 公开契约、受控扩展 | API 契约 | 契约 | 生态 | N/A | 无 | 定版版本规划 |
| V0.8 | V0.8.0.0 | SDK | SDK 开发包 | SDK 与工具 | sdk | sdk | SDK 事实 | — | 扩展开发 | 受控扩展 | SDK 契约 | 契约 | 生态 | N/A | 无 | 定版版本规划 |
| V0.8 | V0.8.0.0 | 扩展能力 | 平台扩展能力 | SDK 与工具 + 外部边界 | 扩展边界 | 扩展 | 扩展契约事实 | 通过端口扩展 | 扩展开发 | 受控扩展 | 扩展契约 | 契约 | 生态 | N/A | 无 | 定版版本规划 |
| V0.8 | V0.8.0.0 | 受控智能辅助 | 受控 AI 辅助 | SDK 与工具 + 领域与基础 | AI 辅助（受控） | 扩展边界 | AI 辅助事实 | — | AI 受校验/可审计/人工确认 | AI 不得绕过工程/控制边界 | AI 辅助证据 | 契约 | 用户 | GAP：AI 辅助仅目标/骨架，无独立架构承担者与安全边界裁决 | 承担者缺失 | 定版版本规划 |
| V0.8 | V0.8.0.0 | 集中管理 | 集中管理 | 进程装配 + 应用与运行核心 | 平台服务 | 集中管理服务 | 集中管理事实 | 集中管理 | — | 管理授权 | 集中状态 | 契约 | 运维 | GAP：集中管理事实所有权与独立服务归属待裁决 | 归属不清 | 定版版本规划 |
| V0.8 | V0.8.0.0 | 统一诊断 | 统一诊断 | 应用与运行核心 | runtime.monitor | monitor | 诊断事实 | 统一诊断 | 诊断配置 | 诊断边界 | 诊断日志 | binding/monitor | 运维 | N/A | 无 | 定版版本规划 |

### V0.9.0.0 工程化与生产候选版（RC）（7 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V0.9 | V0.9.0.0 | 高可用 | 高可用 | 部署与资产 + 运行核心 | 平台服务 / Runtime | 部署单元 | 高可用事实 | 恢复/回滚 | — | 故障域 | 恢复/回滚证据 | 质量预算 | 生产运行 | GAP：HA 目标能力无独立架构承担者与故障域 ADR | 承担者缺失 | 定版版本规划 |
| V0.9 | V0.9.0.0 | 灾备 | 灾备 | 部署与资产 + 运行核心 | 平台服务 / Runtime | 部署单元 | 灾备事实 | 灾备恢复 | — | 故障域 | 灾备证据 | 质量预算 | 生产运行 | GAP：DR 目标能力无独立架构承担者 | 承担者缺失 | 定版版本规划 |
| V0.9 | V0.9.0.0 | 安全加固 | 生产安全加固 | 安全合规 | 安全边界 | 各部署单元 | 安全事实 | 安全边界执行 | 安全设计 | 现场最终控制权 | 安全证据 | 安全需求 | 生产 | GAP：V0.9 安全加固是否需要修改现有事实边界待 #1335 评估 | 归属不清 | 定版版本规划 |
| V0.9 | V0.9.0.0 | 升级迁移 | 升级迁移 | 机器契约 + 治理域 | version / Model Engine | version | 兼容事实 | 版本化装载 | 兼容检查 | 兼容契约 | 版本/迁移 | 兼容策略 | 发布链 | N/A | 无 | 定版版本规划 |
| V0.9 | V0.9.0.0 | 兼容性 | 兼容性 | 机器契约 + 治理域 | version / Model Engine | version | 兼容事实 | 版本化装载 | 兼容检查 | 兼容契约 | 版本 | 兼容策略 | 发布链 | N/A | 无 | 定版版本规划 |
| V0.9 | V0.9.0.0 | 规模部署 | 规模部署 | 部署与资产 | 各部署单元 | 部署单元 | 部署事实 | 规模运行 | — | 隔离/故障域 | 规模证据 | 质量预算 | 生产 | GAP：规模部署与多 Runtime 承载待评估 | 扩展位缺失 | 定版版本规划 |
| V0.9 | V0.9.0.0 | 生产运行保障 | 长时间稳定运行保障 | 部署与资产 + 应用与运行核心 | 平台服务 / runtime.monitor | 部署单元 | 运行保障事实 | 长时间稳定运行 | — | 故障域 | 运行证据 | 质量预算 | 生产 | GAP：生产运行保障依赖 HA/DR 承载 | 扩展位缺失 | 定版版本规划 |

### V1.0.0.0 正式 GA（4 个 Functional Revision）

| Product Stage | Product Version | Functional Revision | Capability | Architecture Layer | Subsystem/Engine | Deployment Unit | Fact Owner | Runtime Resp. | Designer Resp. | Security Boundary | Persistence/Runtime Fact | Upstream Contract | Downstream Consumer | Gap | Gap Type | Evidence / Source |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| V1.0 | V1.0.0.0 | 标准发行 | 标准发行 | 部署与资产 + 版本发布 | release | release | 发布事实 | — | — | 受控发布 | 发布基线 | 质量预算 | 交付 | N/A | 无 | 定版版本规划 |
| V1.0 | V1.0.0.0 | 行业起步资产 | 行业起步资产 | 部署与资产 | asset / Kit | asset | 资产事实（ADR-HY-012） | — | 资产使用 | 受控资产 | 资产 | 契约 | 行业 | N/A | 无 | 定版版本规划 |
| V1.0 | V1.0.0.0 | 标准实施/验收工具 | 标准实施与验收工具 | 验证 + SDK 与工具 | tools | tools | 验证事实 | — | 实施/验收 | 受控工具 | 验证证据 | 质量预算 | 交付 | N/A | 无 | 定版版本规划 |
| V1.0 | V1.0.0.0 | 公开扩展契约/兼容政策 | 公开扩展契约与兼容政策 | 机器契约 + 治理 | sdk / version | sdk + version | 公开契约事实 | — | 扩展开发 | 公开契约 | 契约 | 兼容策略 | 生态 | N/A | 无 | 定版版本规划 |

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
| GAP-01 | 多 Runtime | V0.8 | V0.8 多 Runtime 行 | 扩展位缺失 | 多 Runtime 目标能力尚无明确扩展位与独立部署裁决 | #1334 / #1335 |
| GAP-02 | 集中身份权限 | V0.8 | V0.8 集中身份权限 行 | 归属不清 | 身份/权限事实所有权与独立服务归属未定 | #1334 / #1335 |
| GAP-03 | 集中管理 | V0.8 | V0.8 集中管理 行 | 归属不清 | 集中管理事实所有权与独立服务归属待裁决 | #1334 / #1335 |
| GAP-04 | 受控智能辅助 | V0.8 | V0.8 受控智能辅助 行 | 承担者缺失 | AI 辅助仅目标/骨架，无独立架构承担者与安全边界裁决 | #1334 / #1335 |
| GAP-05 | 高可用 | V0.9 | V0.9 高可用 行 | 承担者缺失 | HA 目标能力无独立架构承担者与故障域 ADR | #1334 / #1335 |
| GAP-06 | 灾备 | V0.9 | V0.9 灾备 行 | 承担者缺失 | DR 目标能力无独立架构承担者 | #1334 / #1335 |
| GAP-07 | 安全加固 | V0.9 | V0.9 安全加固 行 | 归属不清 | V0.9 安全加固是否需要修改现有事实边界待评估 | #1335 |
| GAP-08 | 规模部署 | V0.9 | V0.9 规模部署 行 | 扩展位缺失 | 规模部署与多 Runtime 承载待评估 | #1334 / #1335 |
| GAP-09 | 生产运行保障 | V0.9 | V0.9 生产运行保障 行 | 扩展位缺失 | 生产运行保障依赖 HA/DR 承载 | #1335 |
| GAP-10 | 工程治理 | V0.1 | V0.1 工程治理 行 | 承担者缺失 | 多格式导入导出语义收敛仍有后续任务 | #1334 |

## 机械覆盖校验

```text
V0.1  planned 6  / mapped 6
V0.2  planned 9  / mapped 9
V0.3  planned 17 / mapped 17
V0.4  planned 9  / mapped 9
V0.5  planned 9  / mapped 9
V0.6  planned 18 / mapped 18
V0.7  planned 8  / mapped 8
V0.8  planned 11 / mapped 11
V0.9  planned 7  / mapped 7
V1.0  planned 4  / mapped 4

TOTAL planned 98 / mapped 98
Missing = 0
Duplicate = 0
```

> 覆盖校验依据：本矩阵主表共 98 行；每行 Functional Revision 唯一出现（版本内无重复），可机械校验行数=98 且按版本分组计数与 planned 一致。

## 3D / 数字孪生预留

V0.1~V1.0 定版版本规划中未含 3D/数字孪生正式交付。架构要求其预留与 2D 资产、模型、运行语义兼容，当前仅作为**预留/扩展位**（无独立部署单元或架构承担者），不占用版本能力行。归 #1335 评估与 ADR。

## 验收证据（#1332 Independent Acceptance）

1. ✅ 矩阵逐 Functional Revision 映射，共 98 行（planned=98 / mapped=98 / missing=0 / duplicate=0）。
2. ✅ 每行 17 个字段完整（含 Product Stage / Product Version / Functional Revision 独立列）。
3. ✅ 每行均有明确架构承担层/子系统/部署单元及事实所有权归属。
4. ✅ 专项横向复核确认同一事实无多个 Owner。
5. ✅ GAP 清单从 98 行重新汇总并可追溯（Functional Revision → Matrix row → Gap → #1334/#1335）。
6. ✅ 标注 3D/多 Runtime/集中管理/身份权限/智能辅助/HA/DR/规模部署扩展位。
7. ✅ 供 #1333/#1334/#1335 使用。

## 约束与限制

- 本矩阵为追溯/分析交付物，不构成正式规范；不修改 HY-OD-002、不创造新架构。
- 已定版 Functional Revision 均映射到 HY-OD-002 V2.1 已生效架构；GAP 不在此解决。
- 动态评审证据进入 GitHub Issue/PR（#1332）。
- 本文档处于 **评审中**；经项目负责人验收通过后，在 PR 合并前切换为正式 effective 状态。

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
| 2.0 | 2026-08-10 | 重建为 98 个 Functional Revision 逐修订矩阵（17 字段/行）；修 lifecycle=评审中；清理结构；专项横向复核；GAP 重汇 | 架构负责人 | 项目负责人（待验收） |
