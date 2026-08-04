---
doc_id: HY-SWD-RT-001
title: Huayan Runtime 核心详细设计
locale: zh-CN
document_type: software-detailed-design
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.2"
product_baseline: all
owner: software-design-owner
reviewers: [architecture-owner, requirements-owner, security-compliance-owner, operations-owner, qa-owner]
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
trace_links: ["#930", "#994", "#996", "#998", "#1000", "#1005", "#1209", "#1214", "#1216"]
generated_from: null
---

# Huayan Runtime 核心详细设计

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-SWD-RT-001 | 1.2 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 软件设计负责人 | 项目负责人 | 2026-08-03 | 2026-08-03 |
<!-- DOC-CONTROL:END -->

## 目的

定义 Runtime 对已接纳 RuntimePackage 的验证装载、RuntimeSnapshot 执行、运行实例、数据质量、绑定、规则/事件、动作、告警、趋势、页面投影、生命周期、诊断和恢复设计，使运行事实与工程事实分离，并落实外部控制和功能安全边界。

## 适用范围

覆盖 Runtime Qt 应用、运行核心、binding/monitor 能力、Adapter、history、发布/部署协作与受控请求。13 个服务身份和成熟度仅由 ADR-HY-007 登记。本文不复制 ProjectDocument 字段或实例。

## 目标读者

Runtime、标准 C++ 核心、Qt/QML、Adapter、后台服务、历史存储、安全、集成、测试、交付和运维人员。

## 核心原则

1. 生产 Runtime 只读装载已接纳、完整、兼容且版本绑定的 RuntimePackage，并执行其中的 RuntimeSnapshot；不得直接装载可变 ProjectDocument。
2. 工程定义/实例、Release Baseline、RuntimeSnapshot、RuntimePackage、运行实例、实时状态、历史和审计是不同事实域。
3. QML 只呈现运行投影并发起用户请求，不解释协议或拥有执行规则。
4. 外部数据必须保留来源、时间、质量和错误，未知或失效质量不得伪装为正常值。
5. UI 点击、Huayan 校验和权限确认均不等同于现场执行成功或安全联锁。
6. 任何动作必须得到接受、拒绝、失败、超时或完成等明确最终结果。
7. PLC、DCS、SIS 和设备控制器保持实时控制、联锁、保护与功能安全最终责任。
8. 无云、无外部 AI 和受限外网条件下，批准的现场核心路径必须运行。

## 逻辑组成

| 区域 | 责任 | 禁止 |
|---|---|---|
| Runtime App/QML | 页面、导航、状态、告警、趋势、诊断与请求呈现 | 直接协议访问、工程写入、业务规则 |
| Runtime Application | 装载/停止/切换、查询、动作、确认和诊断用例编排 | 依赖 QML 类型、绕过权限或联锁 |
| Runtime Engine | 实例图、生命周期、规则/事件、动作协调和状态转换 | UI、协议会话、长期历史 |
| Binding | 引用解析、求值、类型/质量传播、节流和只读投影 | 最终权限、设备会话、告警生命周期 |
| Monitor | 告警状态、实时趋势、健康与运行诊断 | 动作执行、长期历史所有权 |
| Adapter | 协议会话、外部地址、时间/质量/错误与写入适配 | 工程业务规则、权限最终裁决 |
| History Port | 受控历史写入/查询/保留协作 | 实时告警判定、工程模型 |
| Package/Deployment Adapter | RuntimePackage 读取、完整性、版本、部署配置和回滚入口 | 静默修改 Release Baseline、RuntimeSnapshot、工程或运行语义 |
| App Composition | 进程生命周期、依赖装配、QML 注册和启动诊断 | 领域规则与私有第二契约 |

内层能力使用标准 C++20 类型；Qt 只在应用/UI 或明确 Adapter。服务是部署单元和装配边界，不复制 engine/binding/monitor 规则。

## 启动与装载事务

装载以不可变 RuntimePackage 候选开始：

1. 识别 RuntimePackage、RuntimeSnapshot、Release Baseline、工程修订追踪、目标环境和部署配置引用。
2. 验证来源、完整性、版本、依赖闭包、资源、Schema/契约和兼容结果。
3. 从 RuntimeSnapshot 解析不可变运行计划，不回读可变 ProjectDocument，也不执行未登记脚本、QML 或动态库。
4. 构建新的运行实例上下文、引用索引、BindingGraph、规则/事件计划、监测计划和 Adapter 配置。
5. 在隔离状态完成必需资源和外部依赖预检。
6. 原子激活新实例或失败；不得把半装载实例暴露为运行中。
7. 记录 RuntimePackage、RuntimeSnapshot、Release Baseline/工程修订追踪、配置、验证、启动结果和诊断关联。

无参数启动、缺失工程、不兼容、资源损坏或 Adapter 初始化失败必须进入明确欢迎/错误/降级状态；不得静默装载硬编码工程或未知默认路径。示例/预览只能作为显式测试或演示输入，走正常装载链。

## 运行实例与生命周期

运行实例至少具有唯一实例 ID、RuntimePackage 身份、RuntimeSnapshot/Release Baseline 与工程修订追踪、配置版本、启动代次、生命周期状态和诊断上下文；具体字段由代码契约决定。

状态至少区分未装载、校验中、准备中、启动中、运行、受限运行、停止中、已停止、失败和恢复中。状态转换由 Runtime Application/Engine 管理，QML 仅消费投影。

停止顺序先拒绝新敏感请求，再排空或终止受控任务、刷新必要历史/审计、停止 Adapter、释放运行上下文。异常退出后最后状态不得被记录为正常停止。

## 数据入口与质量

Adapter 将外部数据标准化为带来源、目标、值、数据类型、源时间、接收时间、序列、质量和错误的运行更新。具体字段进入机器契约，不在本文复制。

- 未知来源、未知目标、类型不兼容、乱序/重复和过期数据按策略拒绝或标记。
- 断线、超时、转换失败和外部错误传播为非正常质量。
- Binding、规则、告警、趋势和 UI 必须消费质量，不只消费值。
- fallback/模拟值必须明确标识来源和质量，不能伪装为现场值。
- 实时状态保留策略与历史存储分离；内存缓存不冒充长期事实。

## BindingGraph

装载阶段把已验证 Binding 定义解析为只读运行图。每个节点和边具有稳定工程引用、类型、方向和质量策略。运行时更新只改变运行值与计算状态，不改变工程定义。

Binding 求值要求确定性输入快照、类型检查、质量传播、循环/深度保护和可观测耗时。目标属性不可写或依赖失效时产生可定位诊断。向外部写入的 Binding 不得绕过 Controlled Property Write Action 及其独立写入生命周期。

## 规则与事件

规则/事件从固定发布定义构建执行计划。触发输入关联运行实例、工程对象、来源时间、质量和因果链。规则执行不得使用任意未登记脚本或 QML 表达式作为默认扩展机制。

循环、风暴、重入、陈旧输入和依赖故障必须有界并可诊断。事件的已接收、已过滤、已处理和失败状态不能混为一条“成功”日志。规则输出若形成敏感动作，仍进入完整动作管道。

## 动作请求与结果

动作链固定为：

1. UI、Rule 或获授权调用方提出 Action Request，并建立 Action Execution。
2. 解析运行实例、目标、Action 定义、参数、预期状态和幂等/关联标识。
3. 验证主体、角色、最小权限、会话状态、输入、版本和重放边界。
4. 执行 Huayan 侧前置条件、互锁引用和获授权确认。
5. Invoke Command Action 形成 Command Request，并跟踪 Command 的接受/拒绝、执行和结果；Controlled Property Write Action 进入独立写入生命周期。
6. Adapter 只把已解析的 Command 或受控写入映射到外部控制边界。
7. 外部 PLC/DCS/SIS/设备控制器进行最终许可和执行。
8. 收集 Command、写入和外部反馈证据，按 Action 自身权威完成条件形成 Action Result。
9. 更新运行投影、诊断和审计关联；不得把 Action Accepted、发送成功、外部接收或写入 Applied 混同为设备 Command 成功。

重试必须服从幂等、当前状态、授权有效期和外部约束；结果未知时不得自动重复敏感写入。Runtime 可以拒绝任何不安全、不兼容或不可审计请求。

## 告警

Monitor 根据已发布告警定义和带质量输入维护告警状态机。激活、恢复、确认、搁置等状态与具体枚举由机器契约决定，但必须保留来源、条件、严重度、时间、质量、主体和审计关联。

质量无效、规则故障或时钟异常不能自动当作“已恢复”。告警确认是人员处置记录，不是条件恢复或安全保护。实时告警状态由 monitor 管理，长期事件记录由 history/审计端口保存。

## 趋势与历史

实时趋势使用有界窗口和明确质量投影；长期历史通过 HistoryWritePort 写入 storage.history。采样、聚合、保留和压缩数值由版本质量预算和存储设计确定。

历史不可用不得阻止必要的实时状态与外部安全系统运行，但必须产生显式受限状态、数据丢失风险和恢复结果。补写、重放或时钟修正不得破坏顺序与来源追踪。

## 页面与运行投影

Runtime QML 从 RuntimeQueryPort/ViewModel 获取页面、组件、值、质量、告警、趋势、权限和动作状态投影。QML 不直接遍历可变 ProjectDocument，不保存运行值为工程字段，也不调用 Adapter。

组件入口必须在装载时验证来源和兼容；运行期间不得从用户可写目录动态执行未验证 QML。状态合成遵循正式体验/资产规范，视觉状态不能改变动作许可。

## 配置与秘密

运行配置与工程修订、Release Baseline、RuntimeSnapshot、RuntimePackage 和秘密分离并版本绑定。秘密只通过受控引用和外部设施解析，不进入 ProjectDocument、RuntimePackage 通用清单、日志或 UI。配置缺失、撤销或不兼容默认失败关闭或进入已批准的受限模式。

环境变量、文件、服务或设备参数的具体优先级由部署配置规范定义；Runtime 不静默选择未知备用地址或凭据。

## 并发与调度

数据接收、Binding、规则、告警、趋势、动作和 UI 更新可以并发，但同一运行实例的状态变化必须具有确定顺序和因果关联。动作与生命周期控制优先于非关键 UI 刷新和诊断导出。

线程数、执行器、锁和实时调度方案由代码设计与版本性能预算决定。不得用 UI 线程承担协议 I/O、长期存储或无界规则执行；队列必须有容量、背压、丢弃/拒绝策略和质量诊断。

## 故障隔离、恢复与回滚

- Adapter 故障隔离到对应连接/目标，传播非正常质量，不伪造全局正常。
- Binding/规则/监测单元故障产生局部诊断；安全或完整性不确定时相关动作失败关闭。
- history、审计或外部依赖故障进入明确受限状态；恢复重新验证身份、权限、版本与完整性。
- 进程重启从批准制品和受控配置重建，不以未验证内存快照替代事实。
- 回滚选择以前批准且兼容的制品/配置组合，形成新的部署和启动证据。
- 诊断导出需脱敏并限制工程、客户数据和现场拓扑。

## 在线变更与热更新边界

当前基线不批准绕过发布链的通用热修改。在线诊断只读；受控发布通过新的 RuntimePackage 与 Deployment/Load/Admission/Activation 过程生效。运行变化回流 Designer 时形成差异/ChangeSet，经人工合并、验证和新修订后重新发布。

未来局部热更新必须独立定义可变范围、原子切换、状态迁移、兼容、回滚、权限、审计和外部控制影响，并经需求、安全设计、ADR 和版本验证；在此之前 Runtime 拒绝未知在线变更。

## 端口

| 端口 | 调用方 | 提供方 | 结果 |
|---|---|---|---|
| RuntimeLifecyclePort | App/Backend/运维 | Runtime Application | 装载、启动、停止、恢复与最终状态 |
| RuntimeQueryPort | QML、诊断、受控 API | Engine/Binding/Monitor 投影 | 带实例、版本、时间和质量的只读状态 |
| RuntimeActionPort | QML、规则、受控 API | Action Coordinator | 接受/拒绝/失败/超时/完成及审计关联 |
| RuntimeDataIngressPort | Adapter | Runtime Engine/Binding | 标准数据、质量和诊断 |
| AdapterControlPort | Action Coordinator | Adapter | 外部映射与明确结果 |
| HistoryWritePort | Monitor/Engine | storage.history | 写入、背压、失败和恢复结果 |
| RuntimeDiagnosticsPort | 各运行能力 | monitor/observability Adapter | 分类诊断、健康和关联 |
| RuntimePackagePort | Lifecycle | package/release Adapter | 不可变、已验证、版本绑定且通过接纳条件的 RuntimePackage |

跨进程时端口由 `schemas/` 中的版本化契约承载；本文不选择 IPC 或消息系统。

## 当前、目标、迁移与候选

| 状态 | 事实 |
|---|---|
| current | Qt Runtime、QML 内嵌预览工程、历史单进程类、Adapter 代码和 13 个服务构建目标并存；多数目标服务仍为 skeleton。 |
| target | Runtime App、engine、binding、monitor、Adapter 和 history 围绕已接纳 RuntimePackage、RuntimeSnapshot、质量与明确动作结果闭环。 |
| transition | QML 内嵌工程、frontend/backend 类名、旧 RuntimeDataBridge/RuleEngine 等通过防腐层单向迁移；不双写、不提升为目标身份。 |
| candidate | IPC/消息总线、生产数据库、局部热更新、插件/脚本、多节点集群和实时调度须独立裁决。 |

## 验证策略

- RuntimePackage 来源、摘要、版本、RuntimeSnapshot/Release Baseline 追踪、依赖、资源与兼容正反例；半装载实例不可见。
- 启动、停止、崩溃恢复、回滚和受限运行状态测试。
- 数据类型、时间、乱序、重复、超时、断线和质量传播测试。
- BindingGraph 循环、类型、陈旧输入、质量和确定性测试。
- 规则风暴、重入、因果链、故障与动作升级测试。
- 动作权限、确认、互锁、幂等、重放、超时、未知结果、外部拒绝和审计测试。
- 告警激活/恢复/确认、无效质量和历史故障测试。
- 无云/无 AI/断网核心运行、未验证 QML 拒绝和秘密隔离测试。
- 性能、容量与恢复时间数值由版本绑定质量预算验证。

## 安全与功能安全边界

Runtime 发起和记录受控请求，但不成为 PLC/DCS/SIS 的安全联锁或最终许可层，不默认声明 SIL/PL、安全认证或法规符合性。安全相关失败不得静默降级为允许；恢复、重试和回滚后重新验证身份、权限、完整性及外部约束。

## 约束与限制

本文不批准通信协议、IPC、消息总线、数据库、线程/实时调度、性能数值、插件/脚本、通用热更新、自动现场写入或功能安全责任；不提升 skeleton 服务成熟度。

## 相关文档与追踪

- [Runtime 架构](../04-系统架构/Runtime架构.md)
- [运行视图](../04-系统架构/运行视图.md)
- [数据视图](../04-系统架构/数据视图.md)
- [集成视图](../04-系统架构/集成视图.md)
- [工程文档模型详细设计](工程文档模型详细设计.md)
- [模型与资产详细设计](模型与资产详细设计.md)
- [安全需求](../03-需求规格/安全需求.md)
- GitHub Issue #1005

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.2 | 2026-08-03 | 统一 RuntimePackage 端口、身份与运行装载术语 | 软件设计负责人 | 项目负责人 |
| 1.1 | 2026-08-03 | 对齐 RuntimePackage 装载和 Action/Command/Adapter 执行链 | 软件设计负责人 | 项目负责人 |
| 1.0 | 2026-07-29 | 建立 Runtime 装载、运行、质量、动作、监测、恢复及安全边界详细设计 | 软件设计负责人 | 项目负责人 |
