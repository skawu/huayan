---
doc_id: HY-ARCH-DES-001
title: Huayan Designer 架构
locale: zh-CN
document_type: designer-architecture
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.2"
product_baseline: all
owner: architecture-owner
reviewers: [product-owner, ux-owner, software-design-owner, qa-owner]
approver: project-owner
approved_on: 2026-08-03
effective_on: 2026-08-03
last_reviewed: 2026-08-03
review_due: 2027-01-29
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links: ["#930", "#942", "#996", "#1148", "#1209", "#1214"]
generated_from: null
---

# Huayan Designer 架构

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-ARCH-DES-001 | 1.2 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-08-03 | 2026-08-03 |
<!-- DOC-CONTROL:END -->

## 目的

定义 Designer 作为模型驱动工业应用工程环境的技术责任、模块边界和在线/离线协作方式，承载已批准 G1～G7 产品设计和业务逻辑引擎设计期能力，而不改写页面、一级工作区、工程形态或基础交互流程。

## 适用范围

覆盖 Designer 应用壳、QML 表现、Application Service/ViewModel、工程编辑、业务逻辑工作区、资产与模板、校验、仿真、预览、发布准备和受控联机。23 个主页面、7 个一级工作区及六种工程/资产形态以 #930 冻结设计为准。

## 目标读者

产品、体验、架构、Designer 开发、Runtime/Backend、工程服务、测试与扩展开发人员。

## 架构角色

Designer 是工程 IDE，不是 Runtime 前端、后台服务或现场设备控制端。离线与联机使用同一工程格式；联机只增加 Runtime/Backend 连接、版本与差异核对、诊断、受控发布和审计，不产生第二套在线工程。

Designer 中的业务逻辑工作区用于设计、配置、校验和仿真业务逻辑，不是“引擎开发环境”，也不新增第八个一级工作区。业务逻辑引擎的生产执行责任属于 Runtime 后台。

## 业务逻辑模型归属

Designer 中的“业务逻辑定义”是 Industrial Application Definition / Instance 行为编排的编辑聚合：可复用结构属于 Industrial Application Definition 或版本化模板/资产，工程对象选择、成员绑定和工程特定参数属于 Industrial Application Instance。Designer 不维护独立业务逻辑工程根，也不复制 Trigger、Condition、Rule、Action、Action Plan 或对象 Command 的语义。

发布准备从已验证工程形成 Release Baseline、RuntimeSnapshot 和 RuntimePackage。Designer 可以编排和呈现构建任务，但生产 Runtime 不直接装载 Designer 工作副本或可变 ProjectDocument。

## 模块边界

| 模块 | 责任 | 禁止 |
|---|---|---|
| 应用壳与工作区 | 导航、窗口、工作区组织、任务状态和错误呈现 | 拥有领域规则、改变 G1～G7 一级信息架构 |
| QML 表现层 | 页面布局、业务逻辑画布交互、视觉状态和可访问性 | 深写 ProjectDocument、执行生产业务逻辑、直连协议或设备 |
| Application Service / ViewModel | 用例、命令、撤销栈、保存、校验、业务逻辑仿真、对象引用、资产查询、在线连接与发布协调 | 将 Qt 类型泄漏到内层、绕过工程命令直接修改深层结构 |
| 工程编辑核心 | 模型和业务逻辑变更、引用一致性、修订和问题定位 | UI 状态或运行实例进入工程事实 |
| 业务逻辑设计能力 | 触发、条件、步骤、等待、超时、重试、人工确认、失败策略的设计与确定性检查 | 现场真实执行、协议写入、任意生产脚本 |
| 资产与模板 | 浏览、选择、实例化业务逻辑模板和其他资产，提示来源/版本/兼容 | 静默覆盖工程、隐藏依赖、将客户地址固化为通用模板 |
| 联机与发布 Adapter | Runtime/Backend 会话、业务逻辑运行状态查询、差异、诊断、部署请求和结果 | 绕过授权、审计、发布链和外部约束 |
| UI sidecar | 窗口布局、工作区状态、画布视口和撤销恢复辅助 | 成为 ProjectDocument 一部分 |

## 主要输入与输出

- 输入：用户任务、工程修订、业务逻辑设计意图、工程对象、资产/模板、Schema/版本约束、Runtime/Backend 的受控状态与诊断。
- 输出：工程命令和修订、Industrial Application Instance 中的业务逻辑聚合、校验问题、仿真结果、差异与影响摘要、Release Baseline/RuntimePackage 构建请求、审计关联和明确成功/失败结果。
- 产品页面负责表达用户任务；架构端口负责保证命令、状态和事实边界，二者不得互相替代。

## 业务逻辑工作区

业务逻辑工作区沿用已冻结的“工作区活动栏—上下文资源树—编辑器页签”基础结构，架构上至少协作以下能力：

- 业务逻辑目录与模板查询；
- 工程对象与业务节点资源查询；
- 业务逻辑编辑命令和撤销重做；
- 局部与全局校验；
- Mock 输入和离线仿真；
- 问题定位和执行轨迹投影；
- 发布影响摘要和版本比较；
- 受控在线只读诊断。

具体画布布局、节点视觉、检查器字段和交互细节由体验设计和 Designer 详细设计承担。

## 离线运行

Designer 核心工程路径在无 Runtime、无外部网络、无云和无外部 AI 时必须可启动并完成创建、打开、编辑、保存、撤销/重做、静态校验、业务逻辑 Mock 仿真、资产引用和发布准备。模板和内置资产必须以受控文件/配置/资产形态提供，不以网络可用性作为核心前提。

Mock 仿真使用虚构或显式模拟的输入和对象状态，不得连接现场设备或被表述为真实控制验证。

## 受控联机

1. 用户显式选择 Runtime/Backend 目标并完成身份与权限确认。
2. Designer 读取版本、工程摘要、业务逻辑运行状态和诊断，形成差异与兼容结果。
3. 任何配置、部署或写入请求显示目标、范围、影响和验证状态。
4. 请求由 Runtime/Backend 与适配边界执行授权、输入校验、外部控制约束、结果反馈和审计。
5. 失败关闭并保留工程、运行和审计事实；Designer 不直接连接 Modbus、MQTT、OPC UA、CAN 或现场设备。
6. 当前基线不允许 Designer 绕过发布链直接修改生产业务逻辑运行实例。

## 与模型驱动核心协作

所有页面、模型、数据、绑定、Action、业务逻辑聚合、告警、趋势和发布操作最终转化为应用用例，不由 QML 直接修改深层持久化结构。Designer 消费 ProjectDocument 机器契约但不复制字段事实；业务逻辑聚合的机器投影、资产实例化、引用解析和兼容结果由核心/工程端口提供。

业务逻辑工作区默认使用工程对象和公开能力。Tag、协议地址和原始变量可在 Binding、适配配置或高级诊断中呈现，但不得成为通用业务逻辑模板的主要语义。

## 扩展面

- UI 组件扩展只进入表现与受控组件 Adapter。
- 模型、业务逻辑模板、业务节点和其他资产扩展通过来源、版本、兼容、能力要求、权限与验证边界进入工程。
- 工具面板和行业工作区可扩展，但不得改变一级工作区、工程格式和发布/在线安全边界。
- 业务节点不得直接访问协议或私有存储；敏感动作必须进入 Action → Command Request/受控属性写入 → Adapter 正式管道。
- 插件加载、ABI、任意脚本和沙箱方案未获批准，不在本文冻结。

## 当前、目标与迁移

| 状态 | 事实 |
|---|---|
| current | Qt/QML Designer、部分工程保存/加载、启动页和原型资产存在；完整 G5 流程和业务逻辑引擎设计期闭环尚未全部实现。 |
| target | 23 页面与 7 工作区通过统一用例端口覆盖工程、模型、资产、业务逻辑、校验、仿真、发布和受控联机。 |
| transition | 历史 DesignerShell、controller、旧 ProjectModel、简化画布和分散页面逻辑按独立 Atomic Task 对齐。 |
| candidate | 多人协同、通用在线热修改、插件运行时、任意脚本和云端依赖需独立裁决。 |

## 质量与安全关注

保存原子性、撤销一致性、长任务可取消/可恢复、业务逻辑校验可定位、仿真与真实运行明确区分、资产来源与兼容可见、联机差异可审计。Designer 不承担外部实时控制、联锁、保护或功能安全责任。

## 验证关注

离线端到端、保存/恢复、撤销/重做、业务逻辑引用与校验、Mock 仿真、资产实例化、版本差异、越权/断连/不兼容、发布失败关闭和无 AI 降级测试共同验收。

## 约束与限制

本文不修改 #930 冻结的产品流程、页面数量、设计系统、模板形态、工程格式或 UI 高保真设计；不定义类、信号槽、线程模型、具体节点枚举和内部 API。

## 相关文档与追踪

- [模型驱动核心架构](模型驱动核心架构.md)
- [Runtime 架构](Runtime架构.md)
- [运行视图](运行视图.md)
- [业务逻辑引擎定位与架构边界](ADR/ADR-HY-011-业务逻辑引擎定位与架构边界.md)
- [ADR-HY-005](ADR/ADR-HY-005-C++20与Qt技术基线.md)
- [软件需求](../03-需求规格/软件需求.md)
- [安全需求](../03-需求规格/安全需求.md)
- [Designer 交互设计入口](../06-体验设计/Designer交互设计入口.md)
- GitHub Issue #930、#996、#1148

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.2 | 2026-08-03 | 明确 Designer 业务逻辑聚合与发布准备边界 | 架构负责人 | 项目负责人 |
| 1.1 | 2026-07-30 | 增加业务逻辑工作区、校验仿真和发布协作架构边界 | 架构负责人 | 项目负责人（已通过） |
| 1.0 | 2026-07-29 | 建立 Designer 技术承载、离线基线与受控联机边界 | 架构负责人 | 项目负责人 |
