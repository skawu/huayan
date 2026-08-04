---
doc_id: HY-SWD-DES-001
title: Huayan Designer 核心详细设计
locale: zh-CN
document_type: software-detailed-design
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.3"
product_baseline: all
owner: software-design-owner
reviewers: [architecture-owner, ux-owner, requirements-owner, qa-owner, security-compliance-owner]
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
trace_links: ["#930", "#996", "#998", "#1000", "#1003", "#1209", "#1214", "#1216"]
generated_from: null
---

# Huayan Designer 核心详细设计

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-SWD-DES-001 | 1.3 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 软件设计负责人 | 项目负责人 | 2026-08-03 | 2026-08-03 |
<!-- DOC-CONTROL:END -->

## 目的

定义 Designer 在已冻结产品流程下的内部职责、状态、端口、编辑事务、离线/联机协作、预览发布、长任务与诊断设计，为 Qt 6/QML 实现提供稳定 hard seam，而不以当前 QML/JS 临时结构替代目标设计。

## 适用范围

覆盖 23 个主页面/主任务界面和 7 个一级工作区背后的软件协作。页面身份、导航和稳定交互以《Designer 信息架构与页面基线》及体验设计文档为产品事实；动态实现范围与验收由对应 Atomic Task 规定；ProjectDocument 字段以唯一 Schema 为事实。本文不复制页面规格或 ProjectDocument 实例。

## 目标读者

架构师、Designer Qt/QML 与 C++ 开发人员、工程服务与 Runtime 协作开发人员、测试工程师和代码评审人员。

## 冻结输入

- 工程骨架优先，模型与画面双轨协同，发布前强制语义收敛。
- 七工作区承载九功能域；工作区活动栏、上下文资源树、编辑器页签构成三层导航。
- 新建工程先进入项目驾驶舱；继续开发恢复上下文且驾驶舱始终可达。
- 首次配置/缺口修复可使用八阶段引导，完成后回归七工作区。
- Designer 采用 QML View → ViewModel/Application Service → 领域合同 → 基础设施 Adapter 四层 seam。
- 离线和在线共用同一 ProjectDocument；在线只通过 Runtime Backend。
- 在线变化通过 ChangeSet 差异、校验、人工合并形成新修订。
- Action 不直连协议客户端；发布校验分阻断、警告、提示、通过。
- 现有代码是迁移输入，不能反向修改冻结产品设计。

## 业务逻辑工程投影

Designer 业务逻辑编辑器操作 Industrial Application Definition / Instance 的行为编排投影，而不是独立业务逻辑模型。Trigger、Condition、Rule、Action、Action Plan、对象角色和工程绑定仍由统一模型语义拥有；业务逻辑画布、节点和连接只是受控编辑表示。

可复用业务结构进入 Industrial Application Definition 或版本化模板/资产；具体对象分配、成员绑定和工程特定配置进入 Industrial Application Instance。保存、撤销、校验和迁移必须保持这一所有权边界。

## 逻辑分层

| 层 | 责任 | 禁止 |
|---|---|---|
| QML View | 呈现、布局、焦点、输入、状态可视化和无业务副作用事件 | 深层对象树写入、文件 I/O、网络、领域校验 |
| ViewModel/Presentation Model | 页面投影、选择、命令状态、局部草稿、异步进度和问题定位 | 成为第二 ProjectDocument、持久化业务事实 |
| Application Service | 打开/创建/编辑/撤销/校验/资产实例化/预览/发布/联机用例编排 | 依赖 QML 类型、绕过领域端口写文件或设备 |
| Domain/Application Contract | 工程命令、查询、修订、引用、验证、资产和发布语义 | Qt、服务实现和存储细节 |
| Infrastructure Adapter | Repository、Schema、资产目录、Runtime Backend、发布和兼容适配 | 拥有产品流程或工程不变量 |
| App Composition | 生命周期、依赖注入、QML 注册、启动诊断和错误页 | 承载业务规则或字段镜像 |

`apps/designer` 只负责 UI、适配和装配；可复用工程逻辑进入 `src/application` / `src/domain` 等目标层。Qt 类型不得穿透到无 Qt 核心。

## 应用壳与工作区协调

应用壳维护当前工程会话、一级工作区、上下文选择、编辑器页签、检查器、问题面板和状态栏的投影。工作区切换只改变视图上下文，不创建独立工程副本。一个对象在模型、画面、数据或逻辑工作区的不同投影共享稳定对象身份和工程修订。

页面/面板的打开状态、分栏尺寸、选中项、缩放、搜索和最近上下文属于 UI sidecar。sidecar 损坏可以恢复默认布局，但不得改变 ProjectDocument 语义。

## 工程会话

DesignerProcess 可以同时管理多个工程会话；每个会话至少包含工程身份、工作副本、持久化基线修订、未保存状态、撤销栈、选择上下文、验证结果、长任务、连接状态和只读原因。具体类型名由实现任务决定。

会话状态至少区分：未加载、打开中、已加载、已修改、校验中、保存中、冲突、恢复候选、只读和关闭中。异步结果必须携带会话 ID 与输入修订，禁止把已关闭或已前进会话的结果写回。

启动页不自动打开最近工程。用户选择继续开发后才创建打开任务；打开失败保留在启动上下文并提供诊断，不用默认工程掩盖错误。

## 命令、查询与撤销

QML 只发送用户意图；ViewModel 将其转换为应用命令。命令含主体、工程会话、目标、前置修订和输入；应用服务返回新修订、变更摘要、问题或冲突。

- 单个用户意图涉及模型、画面、绑定或引用时作为一个逻辑事务。
- 属性局部草稿在确认前只存在 ViewModel；确认后才产生工程命令。
- 撤销/重做记录已接受领域命令及逆向信息，不保存任意 QML 快照。
- 删除、替换、模板实例化和批量操作先计算影响集合，不静默级联。
- 查询返回只读投影和对应修订；View 不保留可绕过命令的可变领域对象。
- 自动保存如获版本需求批准，也只能保存一致快照，不能改变显式冲突语义。

## 创建、打开、保存与恢复

创建工程统一调用 ProjectFactory/Application Service。空白工程、内置模板、示例工程和导入工程使用不同输入策略，但输出进入同一工程会话与 Schema 校验链；模板禁止任意脚本。

打开和保存遵循工程文档模型的原子、校验和恢复规则。最近工程仅是导航记录，不是自动打开许可。恢复候选显示来源、修订、时间、完整性与差异，由用户确认后进入工作副本。

文件选择、路径规范化和存储由 Adapter 完成；QML/JS 不自行拼接绝对路径或直接序列化 ProjectDocument。

## 模型、画面、数据与逻辑协作

模型与画面可并行编辑，但数据源、Tag、Binding、Action、Alarm、History/Trend 和发布引用必须解析到稳定工程对象。尚未收敛的草稿或悬空引用进入问题中心，并在相应对象和工作区可定位。

检查器只编辑当前选中对象的局部属性、Binding 和状态；跨对象编排、规则与全局关系进入逻辑工作区。ViewModel 可以组合投影，不得复制一套独立规则模型。

## 资产与模板消费

Designer 通过 AssetCatalogQueryPort 获取带来源、版本、兼容和验证状态的只读目录，通过 AssetInstantiationPort 产生工程变更计划。拖放、使用模板、应用 Kit 和从示例创建均不得直接改写深层 JSON。

资产预览使用隔离、无副作用投影。未登记或不受信任内容在导入阶段不得执行 QML、脚本或动态库。实例化事务、来源追踪、升级和离线/联机规则由模型与资产详细设计承担。

## 校验与问题中心

校验协调器组合 Schema、聚合、引用、能力、资产、发布和在线差异校验。每个问题具有稳定分类、严重度、来源、对象定位、工作区定位、对应修订和处置说明。

问题中心是验证投影，不成为工程字段事实。双击/导航问题只改变 UI 上下文。陈旧修订的校验结果可供诊断，但不得覆盖当前修订的门禁状态。

发布四级结果语义：

- 阻断：必须修复，不得发布。
- 警告：获授权用户确认并留证后才可继续。
- 提示：保留诊断和追踪，不阻断。
- 通过：形成版本绑定的验证清单。

## 预览与仿真

预览/仿真从固定、已验证的工程修订投影（Preview Engineering Snapshot）启动，使用独立预览会话；该投影不是生产 RuntimeSnapshot，也不直接运行 Designer 的可变对象。预览中的实时值、临时操作和模拟状态属于非生产运行投影，不写回工程。

需要将仿真发现转为工程修改时，生成明确建议或 ChangeSet，由用户审查并通过正常命令链提交。预览失败不影响最后有效工程修订。

## 离线与受控联机

离线是完整基线：创建、编辑、资产、校验、预览/仿真、保存和本地发布不依赖 Runtime Backend 或网络。

联机只增加 Runtime Backend 会话、能力协商、目标识别、只读诊断、差异、受控发布和审计。连接状态与工程编辑状态正交，断线不得丢失未保存编辑或改变工程格式。

Designer 禁止直连现场设备、协议客户端或私有 Runtime 存储。任何写入均由 Runtime/Backend 按权限、安全联锁、确认和审计执行；Alpha 不提供任意热修改。运行变化回流为只读差异或 ChangeSet，人工合并后形成新工程修订。

## 发布协作

发布请求绑定工程修订、目标配置、锁定模型/本体/资产依赖和验证结果，先形成 Release Baseline，再派生 RuntimeSnapshot 并构建 RuntimePackage。PackageBuildPort 返回任务 ID、阶段、四级问题、RuntimePackage 身份或失败；Designer 只呈现和编排，不在 QML 中组装运行包。

构建成功不等于部署许可；发布、部署、运行和回滚证据属于各自责任域。RuntimePackage、运行快照和在线状态不得替代用户工程。

## 长任务与并发

打开、保存、完整校验、导入、资产实例化、预览启动、发布构建、在线差异和 ChangeSet 合并均按长任务处理。长任务必须有不可变输入、会话/修订关联、阶段、进度、取消策略、最终状态和可定位诊断。

同一工程的写命令串行进入修订控制；不同只读查询可并行。取消只能阻止尚未提交的工作，不能伪造已完成提交的回滚。任务完成时先验证会话仍存在且基线未变化。

## 错误、只读与诊断

错误至少区分输入、Schema、引用、资产、权限、冲突、存储、兼容、预览、连接、发布和内部故障。用户消息说明对象和处置；诊断关联会话、任务、修订和阶段并移除秘密、客户数据与现场专有内容。

只读原因必须显式，例如来源只读、权限不足、版本不兼容、冲突待处理或在线策略限制。加载、空、错误、断线、冲突和恢复状态均使用正式 UI 状态，不以空白页或静默失败代替。

## 当前、目标与迁移

| 状态 | 事实 |
|---|---|
| current | Qt 6/QML 应用入口、应用壳、部分控制器、JS 工厂/IO、资产目录、在线桥接和自动化入口存在，但边界仍混合。 |
| target | 七工作区和 23 个主任务界面通过统一会话、ViewModel、应用服务、领域合同与 Adapter 协作，完成离线和受控联机闭环。 |
| transition | 旧 QML 深层写入、JS 序列化、Qt ProjectDocument 控制器和直连仓储采用防腐层单向迁移；不双写、不一次性替换。 |
| candidate | 多人协同、任意热修改、内置代码编辑器、插件 ABI 和脚本环境需独立需求与 Owner Gate。 |

## 验证策略

- 分层依赖静态检查：QML 不直接进行文件/网络/领域写入，核心层无 Qt。
- 工程会话状态、修订冲突、撤销/重做、陈旧异步结果和恢复测试。
- 23 个主任务界面按冻结追踪矩阵映射到用例、状态、QML 与自动测试。
- 空白、模板、示例、导入、继续开发走同一 ProjectFactory 与 Schema 门禁。
- 模型—画面—数据—逻辑引用完整性和问题定位测试。
- 离线无网络闭环、断线保持编辑、在线只读、ChangeSet 人工合并和受控发布测试。
- 北翼中央泵房验收工程只进入测试 fixture/验收资产，不进入正式文档实例。

## 约束与限制

本文不重定义页面数量、工作区、视觉、交互、ProjectDocument 字段、资产格式、通信协议、数据库、插件、脚本或性能数值；不授权 Designer 直连设备、自动在线写入或自动合并 ChangeSet。

## 相关文档与追踪

- [Designer 信息架构与页面基线](../06-体验设计/Designer信息架构与页面基线.md)
- [Designer 架构](../04-系统架构/Designer架构.md)
- [工程文档模型详细设计](工程文档模型详细设计.md)
- [模型与资产详细设计](模型与资产详细设计.md)
- [软件需求](../03-需求规格/软件需求.md)
- [安全需求](../03-需求规格/安全需求.md)
- GitHub Issue #930、#1003

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.3 | 2026-08-03 | 区分预览工程修订投影与 RuntimeSnapshot | 软件设计负责人 | 项目负责人 |
| 1.2 | 2026-08-03 | 明确业务逻辑聚合与 RuntimePackage 发布协作 | 软件设计负责人 | 项目负责人 |
| 1.1 | 2026-07-30 | 将 Designer 页面事实改为引用正式信息架构基线，动态实现范围回归 Atomic Task | 软件设计负责人 | 项目负责人 |
| 1.0 | 2026-07-29 | 建立 Designer 会话、四层 seam、编辑、校验、预览发布和受控联机详细设计 | 软件设计负责人 | 项目负责人 |
