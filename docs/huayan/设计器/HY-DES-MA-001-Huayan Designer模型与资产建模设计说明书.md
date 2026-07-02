# Huayan Designer 模型与资产建模设计说明书

> 文档编码：HY-DES-MA-001  
> 文档名称：Huayan Designer 模型与资产建模设计说明书  
> 版本号：V1.0  
> 修订内容：初次编写  
> 状态：正式发布  
> 适用范围：Huayan Designer 原型设计、交互设计、模型建模入口设计、资产建模入口设计  
> 更新日期：2026-07-01

## 1. 文档目的

本文档用于将 Huayan 的业务架构、技术架构和场景架构转译为 Huayan Designer 的原型设计依据，明确用户在 Designer 中通过哪些页面、入口、流程和操作完成场景、对象、关系、点位、页面、绑定、动作、规则、事件、告警、趋势、接入映射、资产和发布包的建模。

本文档不是产品需求说明书，也不是单纯交互说明书。本文档的核心职责是建立以下映射关系：

```text
业务架构要建什么
→ Designer 用户在哪里建
→ Designer 生成什么模型、模板或资产
→ 技术架构由哪个服务管理
→ 发布链路以什么形态进入 ProjectSnapshot、RuntimePackage 或 DeploymentProfile
```

## 2. 文档目标

1. 明确 Designer 的原型页面必须覆盖哪些建模对象；
2. 明确每个建模入口对应的用户操作、输出模型和后端服务；
3. 明确业务场景如何在 Designer 中转化为工程模型；
4. 明确工程模型如何沉淀为工程资产、设备套件、行业模板和资产包；
5. 明确 Designer 原型审查从页面数量审查升级为建模闭环审查；
6. 明确每个 Designer 页面必须能够生成技术架构要求的模型、资产、模板、发布输入或部署输入；
7. 明确模板态建模与工程态建模的边界；
8. 明确设计期模型主责服务与运行期解释服务的边界。

## 3. 架构转译关系

| 架构类型 | 架构回答的问题 | Designer 需要回答的问题 | Designer 输出 |
|---|---|---|---|
| 业务架构 | 用户要构建什么工业应用、对象和能力 | 用户在哪个入口创建场景、对象、能力和闭环 | 场景模板、工程场景视图、对象模型、能力闭环模型 |
| 技术架构 | 后台服务如何承载模型、资产和运行 | 页面操作生成哪些模型对象，提交给哪个服务 | ProjectDocument、ProjectModel、EngineeringAsset、AssetPackage、ProjectSnapshot、RuntimePackage |
| 场景架构 | Huayan 服务哪些典型工业场景 | 场景如何变成可复用模板或具体工程建模视图 | 行业模板、设备套件、页面模板、规则模板、工程场景视图 |
| Designer 原型 | 用户如何完成建模操作 | 每个建模任务在哪个页面完成 | 页面结构、操作入口、表单、画布、校验和发布流程 |

## 4. 设计原则

1. Designer 是模型驱动工业应用平台的建模入口，不是传统画面绘制工具；
2. 用户从业务场景进入，但最终必须生成技术架构可识别的工程模型、资产或发布输入；
3. 所有场景、对象、关系、规则、能力、事件和闭环必须有明确建模入口；
4. 所有建模入口必须能映射到 ProjectDocument、ProjectModel、EngineeringAsset、AssetPackage、ProjectSnapshot、RuntimePackage 或 DeploymentProfile；
5. Designer 页面不得只做静态展示，必须说明其生成、修改或校验的模型对象；
6. 资产复用和从零建模必须并存；
7. 发布前必须经过模型校验，不能绕过校验直接生成运行包；
8. 原型审查以建模链路完整性为核心，不以页面数量为核心；
9. 模板态建模用于沉淀可复用经验，工程态建模用于构建具体工程事实；
10. Designer 设计期模型主责服务与 Runtime 运行期解释服务必须严格区分。

## 5. 场景建模定位

场景建模在 Designer 中存在两种使用位置。

| 使用位置 | 归属模块 | 用户目的 | 主要输出 | 主责服务 |
|---|---|---|---|---|
| 模板态场景建模 | 资产库 / 模板库 | 将可复用行业经验沉淀为行业模板或场景模板 | IndustryTemplatePackage、ScenarioTemplate、EngineeringAsset、AssetPackage | `hy-service-engineering-asset` |
| 工程态场景建模 | 工程中心 / 场景建模 | 在具体工程中组织对象、关系、能力、规则、事件、页面和闭环 | ScenarioView、ObjectModel、ObjectRelationModel、RuleModel、EventModel、PageModel | `hy-service-engineering-project` |

### 5.1 模板态场景建模

模板态场景建模用于沉淀可复用经验。用户在资产库或模板库中创建行业模板、设备套件、页面模板、规则模板和接入模板。模板态产物不直接等同于某个工程事实，只有被工程实例化后才进入 ProjectModel。

### 5.2 工程态场景建模

工程态场景建模用于组织当前工程中的对象、关系、能力、事件和闭环。工程态产物属于 ProjectDocument 和 ProjectModel，由 `hy-service-engineering-project` 统一管理。

### 5.3 ScenarioView 定义

`ScenarioView` 是工程态的建模组织视图，用于帮助用户按业务场景组织对象、页面、规则、事件和闭环。`ScenarioView` 不是独立后台服务，不是运行时服务，也不是替代 ProjectModel 的新模型体系。RuntimePackage 中如需保留场景导航或对象组织信息，可将 ScenarioView 作为运行端导航元数据或页面组织元数据进入发布包；运行逻辑仍由 ObjectModel、TagModel、BindingModel、ActionModel、RuleModel、EventModel、AlarmModel、TrendModel 和 AdapterMappingModel 承载。

## 6. 资产库、模板库与资产类型定义

Designer 产品上可以同时出现“资产库”和“模板库”两个入口，但二者不是两个数据主责服务。

| 产品入口 | 定位 | 数据主责 |
|---|---|---|
| 资产库 | 管理全部 EngineeringAsset 和 AssetPackage | `hy-service-engineering-asset` |
| 模板库 | 资产库的模板化视图，按对象模板、页面模板、设备套件、行业模板等分类展示 | `hy-service-engineering-asset` |

### 6.1 资产类型定义表

| 类型 | 定义 | 是否 EngineeringAsset | 是否 AssetPackage | 是否可直接创建工程 | RuntimePackage 进入形态 |
|---|---|---:|---:|---:|---|
| 组件资产 | 单个可复用组件、图元、页面部件或资源化能力 | 是 | 可被打包 | 否 | 被页面实例引用后按 PageModel、BindingModel 或资源清单进入 |
| 对象模板 | 可实例化为工程对象的模板 | 是 | 可被打包 | 否 | 实例化后以 ObjectModel 进入 |
| 点位模板 | 可实例化为 TagModel 的点位定义模板 | 是 | 可被打包 | 否 | 实例化后以 TagModel 进入 |
| 页面模板 | 可实例化为 PageModel 的页面结构模板 | 是 | 可被打包 | 可辅助创建工程页面 | 实例化后以 PageModel、BindingModel、资源引用进入 |
| 规则模板 | 可实例化为 RuleModel 或 EventModel 的规则模板 | 是 | 可被打包 | 否 | 实例化后以 RuleModel、EventModel 进入 |
| 接入模板 | 可实例化为 AdapterMappingModel 的接入映射模板 | 是 | 可被打包 | 否 | 实例化后以 AdapterMappingModel 进入 |
| 设备套件 | 围绕某类设备组织对象模板、点位模板、动作模板、告警模板、趋势模板、页面模板和接入模板的组合 | 可包含多个 EngineeringAsset | 是，packageType=`device-kit` | 可加入工程 | 实例化结果进入，套件 Manifest 作为资产引用和追溯信息进入 |
| 行业模板 | 面向行业或典型场景的工程模板包，组合设备套件、页面模板、规则模板、接入模板和默认发布结构 | 可包含多个 EngineeringAsset | 是，packageType=`industry-template` | 是 | 实例化后的 ProjectModel 进入，模板包作为工程来源和资产引用追溯 |
| 资产包 | 多个资产的版本化、可导入导出集合 | 包含 EngineeringAsset | 是 | 取决于 packageType | Manifest、资源清单、实例化结果或资产引用进入 |

### 6.2 术语统一规则

1. EngineeringAsset 是最小可复用资产单元；
2. AssetPackage 是资产集合和版本化交付单元；
3. 设备套件是 AssetPackage 的一种类型；
4. 行业模板是可创建工程的 AssetPackage 类型；
5. 模板库是资产库的产品视图，不对应独立后台微服务；
6. 组件资产、对象模板、页面模板、规则模板和接入模板都属于 EngineeringAsset 类型；
7. 被实例化后的模板内容进入 ProjectModel，未实例化的模板定义不直接作为运行逻辑进入 RuntimePackage。

## 7. Designer 信息架构

| 模块编码 | Designer 模块 | 主要职责 |
|---|---|---|
| DES-M01 | 工程中心 | 工程创建、工程列表、工程状态、工程归档 |
| DES-M02 | 工程总览 | 工程模型摘要、校验状态、发布状态、最近变更 |
| DES-M03 | 场景建模 | 在模板态沉淀行业模板，在工程态组织对象、关系、能力和闭环 |
| DES-M04 | 对象建模 | 创建和维护 ObjectModel |
| DES-M05 | 点位建模 | 创建和维护 TagModel |
| DES-M06 | 关系建模 | 创建对象关系、层级关系和引用关系 |
| DES-M07 | 资产库 / 模板库 | 管理 EngineeringAsset、AssetPackage、设备套件和行业模板 |
| DES-M08 | 页面建模 | 创建 PageModel 和组件结构 |
| DES-M09 | 绑定建模 | 创建 BindingModel |
| DES-M10 | 动作建模 | 创建 ActionModel |
| DES-M11 | 规则与事件建模 | 创建 RuleModel 和 EventModel |
| DES-M12 | 告警与趋势建模 | 创建 AlarmModel 和 TrendModel |
| DES-M13 | 接入映射建模 | 创建 AdapterMappingModel |
| DES-M14 | 模型校验中心 | 执行模型校验和发布前检查 |
| DES-M15 | 发布包中心 | 生成 ProjectSnapshot 和 RuntimePackage |
| DES-M16 | 部署中心 | 创建 DeploymentProfile 并执行部署计划 |
| DES-M17 | 诊断中心 | 查看模型、发布、运行和依赖诊断 |
| DES-M18 | 智能辅助中心 | 辅助生成模型草稿、修复建议和资产推荐 |

## 8. 设计期模型主责与运行期服务边界

Designer 中的设计期模型统一归工程域服务管理，运行期解释和执行归 runtime 域服务管理。

| 设计期模型 | 设计期主责服务 | 运行期解释服务 | 说明 |
|---|---|---|---|
| ObjectModel | `hy-service-engineering-project` | `hy-service-runtime-engine` | 工程期统一保存，运行期形成对象索引和上下文。 |
| TagModel | `hy-service-engineering-project` | `hy-service-runtime-state` | 工程期定义点位，运行期保存实时值。 |
| PageModel | `hy-service-engineering-project` | `hy-service-runtime-binding` / `hy-runtime` | 工程期定义页面结构，运行期解释绑定并由运行端渲染。 |
| BindingModel | `hy-service-engineering-project` | `hy-service-runtime-binding` | 工程期定义绑定，运行期计算绑定值。 |
| ActionModel | `hy-service-engineering-project` | `hy-service-runtime-action` | 工程期定义动作，运行期执行编排。 |
| RuleModel | `hy-service-engineering-project` | `hy-service-runtime-rule` | 工程期定义规则，运行期求值。 |
| EventModel | `hy-service-engineering-project` | `hy-service-runtime-rule` / `hy-service-runtime-engine` | 工程期定义事件，运行期触发和分发。 |
| AlarmModel | `hy-service-engineering-project` | `hy-service-runtime-alarm` | 工程期定义告警，运行期管理告警状态。 |
| TrendModel | `hy-service-engineering-project` | `hy-service-runtime-trend` | 工程期定义趋势，运行期采样和窗口缓存。 |
| AdapterMappingModel | `hy-service-engineering-project` | `hy-service-adapter-*` | 工程期定义映射，接入服务解释协议细节。 |

该边界用于防止 `hy-service-engineering-project` 被理解为运行期大而全服务。V1.0 策略是：工程期模型由 `hy-service-engineering-project` 统一管理，运行期能力由 runtime 和 adapter 服务按能力拆分解释执行。

## 9. 建模对象与入口矩阵

| 建模对象 | Designer 建模入口 | 用户核心操作 | 生成模型 | 设计期主责服务 | RuntimePackage 内容形态 | 部署输入形态 |
|---|---|---|---|---|---|---|
| 模板态场景 | 资产库 / 模板库 / 场景建模 | 创建行业模板或场景模板 | ScenarioTemplate、IndustryTemplatePackage | engineering-asset | 不直接进入；实例化结果进入 | 可作为创建工程输入 |
| 工程态场景 | 工程中心 / 场景建模 | 组织工程对象、关系、能力和闭环 | ScenarioView、ObjectModel、RuleModel、EventModel、PageModel | engineering-project | 可作为导航或组织元数据进入，运行逻辑由子模型承载 | 无 |
| 对象 | 对象建模 | 新建对象、定义类型、属性和层级 | ObjectModel | engineering-project | ObjectModel 进入 | 无 |
| 关系 | 关系建模 | 建立父子、关联、控制、依赖关系 | ObjectRelationModel | engineering-project | 对象关系进入 | 无 |
| 点位 | 点位建模 | 定义点位名称、类型、单位、归属对象 | TagModel | engineering-project | TagModel 进入 | 无 |
| 页面 | 页面建模 | 创建页面、拖拽组件、配置布局 | PageModel | engineering-project | PageModel 与资源引用进入 | 无 |
| 绑定 | 绑定建模 | 将组件属性绑定到状态、规则、告警或权限 | BindingModel | engineering-project | BindingModel 进入 | 无 |
| 动作 | 动作建模 | 定义动作参数、权限、路由和确认策略 | ActionModel | engineering-project | ActionModel 进入 | 无 |
| 规则 | 规则与事件建模 | 定义条件、表达式、互锁和联动 | RuleModel | engineering-project | RuleModel 进入 | 无 |
| 事件 | 规则与事件建模 | 定义事件条件、触发源和消费方 | EventModel | engineering-project | EventModel 进入 | 无 |
| 告警 | 告警与趋势建模 | 定义触发条件、等级、恢复和确认策略 | AlarmModel | engineering-project | AlarmModel 进入 | 无 |
| 趋势 | 告警与趋势建模 | 定义采样点、采样周期和窗口策略 | TrendModel | engineering-project | TrendModel 进入 | 无 |
| 接入映射 | 接入映射建模 | 将外部地址映射到 TagModel | AdapterMappingModel | engineering-project | AdapterMappingModel 进入 | adapter 连接配置可进入部署配置 |
| 工程资产 | 资产库 / 模板库 | 将模型、页面、规则等沉淀为资产 | EngineeringAsset | engineering-asset | 不直接整体进入；实例化结果、资源引用或资产引用进入 | 无 |
| 设备套件 | 资产库 / 模板库 | 组合设备相关模板并加入工程 | AssetPackage(packageType=device-kit) | engineering-asset | 实例化结果进入，Manifest 作为追溯引用进入 | 可作为工程创建或对象创建输入 |
| 行业模板 | 模板库 / 工程中心 | 基于行业模板创建工程 | AssetPackage(packageType=industry-template) | engineering-asset | 实例化后的 ProjectModel 进入，模板来源作为追溯信息进入 | 可作为工程创建输入 |
| 发布快照 | 发布包中心 | 冻结工程版本 | ProjectSnapshot | engineering-project | 作为发布冻结依据，由 package 服务消费 | 无 |
| 运行发布包 | 发布包中心 | 生成可运行发布包 | RuntimePackage、RuntimePackageManifest | engineering-package | RuntimePackage 本体 | 部署服务读取 |
| 部署配置 | 部署中心 | 定义部署节点、目录、实例和资源限制 | DeploymentProfile | engineering-deployment | 不作为 RuntimePackage 本体 | 作为部署输入并与 RuntimePackage 关联 |

## 10. 接入映射建模范围

接入映射建模在 V1.0 中分为“统一建模抽象”和“首批可执行适配器实现”两个层级。

| 层级 | 范围 | 说明 |
|---|---|---|
| 统一建模抽象 | OPC UA、Modbus、MQTT、CAN、REST、图像通道、模拟接入 | Designer 原型和 AdapterMappingModel 需要支持统一抽象，保证模型扩展不破坏架构。 |
| V1.0 必选实现 | 模拟接入、REST、MQTT、Modbus TCP | 用于保证无现场设备测试、通用系统接入、消息接入和典型工业寄存器接入。 |
| V1.0 标准扩展 | OPC UA、CAN、图像通道 | 服务设计和建模入口保留，按项目需要启用；不作为 V1.0 最小可运行闭环的阻断项。 |

V1.0 的 Designer 原型必须展示统一接入映射能力，但工程交付时允许根据项目选择启用具体 adapter。未启用的 adapter 类型不得阻断工程模型校验；只有工程中实际引用的 adapter 类型必须参与发布校验。

## 11. 规则与事件建模边界

V1.0 规则与事件建模采用“图形化条件树 + 参数化规则模板”的方式表达，不开放任意脚本执行。

| 表达方式 | V1.0 策略 | 说明 |
|---|---|---|
| 图形化条件树 | 支持 | 用户通过条件节点、比较节点、逻辑节点、时间窗口节点构建规则。 |
| 参数化规则模板 | 支持 | 常用互锁、联动、告警触发、状态转换以模板方式配置。 |
| 状态机 | 支持有限状态建模 | 用于表达明确状态集合和状态转换条件。 |
| 事件流 | 支持事件触发与消费关系建模 | 事件流用于组织触发关系，不作为独立运行时脚本。 |
| 低代码表达式 | 仅作为受限表达式 | 表达式由 Designer 生成或从白名单函数中配置。 |
| 任意脚本 | 不支持 | V1.0 不允许用户输入任意脚本进入核心运行链路。 |

规则闭环在 Designer 中表达为：

```text
触发条件
→ 图形化条件树 / 参数化规则模板
→ 动作执行
→ 状态反馈
→ 告警、事件或页面反馈
```

## 12. Designer 页面设计依据

### 12.1 DES-P01 工程中心

| 项目 | 内容 |
|---|---|
| 页面目的 | 创建、打开、归档和管理工程。 |
| 建模入口 | 新建空白工程、基于行业模板创建工程、基于资产包创建工程。 |
| 生成模型 | ProjectDocument、ProjectMetadata、ProjectRevision。 |
| 后端接口 | `CreateProject`、`ListProjects`、`GetProject`、`ArchiveProject`。 |
| 原型要求 | 必须展示工程状态、当前修订、校验状态、发布状态、模板来源和最近更新时间。 |

### 12.2 DES-P02 工程总览

| 项目 | 内容 |
|---|---|
| 页面目的 | 展示当前工程模型完整度、资产引用、校验结果和发布状态。 |
| 建模入口 | 进入场景、对象、页面、规则、接入和发布流程。 |
| 生成模型 | 不直接生成模型，作为导航和状态汇总页面。 |
| 后端接口 | `GetProject`、`ValidateProject`、`GetRuntimePackage`、`GetDeploymentStatus`。 |
| 原型要求 | 必须展示模型数量、阻断项数量、资产引用数量、模板来源和最近发布包。 |

### 12.3 DES-P03 场景建模

| 项目 | 内容 |
|---|---|
| 页面目的 | 在模板态沉淀行业模板，在工程态将业务场景转化为对象、关系、能力、事件和闭环。 |
| 建模入口 | 模板态新建场景模板；工程态新建场景视图、选择场景模板、拖入对象、配置能力闭环。 |
| 生成模型 | 模板态生成 ScenarioTemplate、IndustryTemplatePackage；工程态生成 ScenarioView、ObjectModel、ObjectRelationModel、RuleModel、EventModel。 |
| 后端接口 | `UpdateProjectModel`、`ValidateProject`、`CreateAsset`、`CreateAssetPackage`、`RecommendAssets`。 |
| 原型要求 | 必须明确“模板态”和“工程态”切换，必须提供“场景 → 对象 → 关系 → 能力 → 事件 → 闭环”的可视化建模路径。 |

### 12.4 DES-P04 对象建模

| 项目 | 内容 |
|---|---|
| 页面目的 | 建立工程中的对象模型。 |
| 建模入口 | 新建对象、选择对象模板、从设备套件实例化对象、配置对象属性、配置对象层级。 |
| 生成模型 | ObjectModel。 |
| 后端接口 | `UpdateProjectModel`、`AddAssetReference`、`ValidateProject`。 |
| 原型要求 | 必须展示对象树、对象属性面板、对象模板入口、设备套件入口和对象关系入口。 |

### 12.5 DES-P05 点位建模

| 项目 | 内容 |
|---|---|
| 页面目的 | 为对象定义状态点、命令点、计算点和派生点。 |
| 建模入口 | 新建点位、批量导入点位、从对象模板或设备套件生成点位、从接入映射生成点位。 |
| 生成模型 | TagModel。 |
| 后端接口 | `UpdateProjectModel`、`ValidateProject`。 |
| 原型要求 | 必须支持点位类型、单位、质量码策略、归属对象和归档策略配置。 |

### 12.6 DES-P06 关系建模

| 项目 | 内容 |
|---|---|
| 页面目的 | 定义对象之间的层级、关联、控制、依赖和引用关系。 |
| 建模入口 | 关系画布、关系表、对象详情页关系标签、场景建模画布。 |
| 生成模型 | ObjectRelationModel、BindingModel、RuleModel 引用。 |
| 后端接口 | `UpdateProjectModel`、`ValidateProject`。 |
| 原型要求 | 必须支持关系方向、关系类型、关系约束和关系影响范围展示。 |

### 12.7 DES-P07 资产库 / 模板库

| 项目 | 内容 |
|---|---|
| 页面目的 | 管理组件资产、对象模板、页面模板、规则模板、接入模板、设备套件、行业模板和资产包。 |
| 建模入口 | 创建资产、从当前工程沉淀资产、创建设备套件、创建行业模板、导入资产包、导出资产包。 |
| 生成模型 | EngineeringAsset、AssetPackage、AssetManifest、AssetReference。 |
| 后端接口 | `CreateAsset`、`CreateAssetPackage`、`ListAssets`、`ResolveAssetReference`、`ImportAssetPackage`、`ExportAssetPackage`。 |
| 原型要求 | 必须区分资产、模板、套件、行业模板和资产包；模板库作为资产库的产品视图，不引入新的数据主责服务。 |

### 12.8 DES-P08 页面建模

| 项目 | 内容 |
|---|---|
| 页面目的 | 创建运行端页面结构和组件树。 |
| 建模入口 | 新建页面、选择页面模板、拖拽组件、配置布局。 |
| 生成模型 | PageModel。 |
| 后端接口 | `UpdateProjectModel`、`CreateResourceRef`、`ValidateProject`。 |
| 原型要求 | 页面设计器必须明确每个组件的模型属性、资源引用和绑定入口。 |

### 12.9 DES-P09 绑定建模

| 项目 | 内容 |
|---|---|
| 页面目的 | 将页面组件属性绑定到运行状态、告警状态、规则结果和权限状态。 |
| 建模入口 | 组件属性面板、绑定编辑器、绑定列表。 |
| 生成模型 | BindingModel。 |
| 后端接口 | `UpdateProjectModel`、`ValidateProject`。 |
| 原型要求 | 必须支持绑定源选择、目标属性选择、表达式、质量码显示和异常提示。 |

### 12.10 DES-P10 动作建模

| 项目 | 内容 |
|---|---|
| 页面目的 | 定义用户动作、系统动作和联动动作。 |
| 建模入口 | 动作列表、对象详情页动作标签、页面组件动作属性。 |
| 生成模型 | ActionModel。 |
| 后端接口 | `UpdateProjectModel`、`ValidateProject`。 |
| 原型要求 | 必须配置动作参数、权限点、互锁规则引用、动作路由和确认策略。 |

### 12.11 DES-P11 规则与事件建模

| 项目 | 内容 |
|---|---|
| 页面目的 | 通过图形化条件树和参数化规则模板定义规则、事件、互锁和业务闭环。 |
| 建模入口 | 规则编辑器、事件编辑器、闭环画布、规则模板实例化入口。 |
| 生成模型 | RuleModel、EventModel、ActionModel 引用。 |
| 后端接口 | `UpdateProjectModel`、`ValidateProject`、`ExplainValidationResult`。 |
| 原型要求 | 必须支持“触发条件 → 图形化条件树 / 规则模板 → 动作执行 → 状态反馈 → 告警或事件”的闭环建模，不开放任意脚本输入。 |

### 12.12 DES-P12 告警与趋势建模

| 项目 | 内容 |
|---|---|
| 页面目的 | 定义告警条件、恢复条件、确认策略、抑制策略和趋势采样。 |
| 建模入口 | 告警列表、趋势列表、对象详情页告警趋势标签。 |
| 生成模型 | AlarmModel、TrendModel。 |
| 后端接口 | `UpdateProjectModel`、`ValidateProject`。 |
| 原型要求 | 必须支持告警等级、确认、抑制、联动动作和趋势采样窗口配置。 |

### 12.13 DES-P13 接入映射建模

| 项目 | 内容 |
|---|---|
| 页面目的 | 将外部协议地址、Topic、寄存器、节点、帧字段或接口字段映射为 TagModel。 |
| 建模入口 | 接入连接配置、映射表、批量导入、映射校验。 |
| 生成模型 | AdapterMappingModel、TagModel 引用。 |
| 后端接口 | `UpdateProjectModel`、`ValidateProject`、`GetAdapterState`。 |
| 原型要求 | 必须支持统一抽象；V1.0 必选实现覆盖模拟接入、REST、MQTT、Modbus TCP；OPC UA、CAN、图像通道作为标准扩展适配器建模类型。 |

### 12.14 DES-P14 模型校验中心

| 项目 | 内容 |
|---|---|
| 页面目的 | 统一展示结构校验、引用校验、类型校验、发布校验和版本兼容校验结果。 |
| 建模入口 | 校验结果跳转到对应建模页面修复。 |
| 生成模型 | ModelValidationResult。 |
| 后端接口 | `ValidateProject`、`ExplainValidationResult`。 |
| 原型要求 | 必须支持 blocker、error、warning 分级和问题定位跳转。 |

### 12.15 DES-P15 发布包中心

| 项目 | 内容 |
|---|---|
| 页面目的 | 生成 ProjectSnapshot 和 RuntimePackage。 |
| 建模入口 | 发布向导、发布记录、发布包详情。 |
| 生成模型 | ProjectSnapshot、RuntimePackage、RuntimePackageManifest。 |
| 后端接口 | `GenerateProjectSnapshot`、`BuildRuntimePackage`、`ValidateRuntimePackage`、`ExportRuntimePackage`。 |
| 原型要求 | 发布前必须展示校验状态、工程版本、资产版本、资源引用和兼容结果。 |

### 12.16 DES-P16 部署中心

| 项目 | 内容 |
|---|---|
| 页面目的 | 将 RuntimePackage 部署到运行环境。 |
| 建模入口 | 部署配置、部署计划、执行部署、回滚部署。 |
| 生成模型 | DeploymentProfile、DeploymentPlan、DeploymentRecord。 |
| 后端接口 | `CreateDeploymentPlan`、`ExecuteDeployment`、`RollbackDeployment`、`GetDeploymentStatus`。 |
| 原型要求 | 必须展示目标节点、服务实例、部署目录、版本兼容和回滚路径。DeploymentProfile 是部署输入，不作为 RuntimePackage 本体。 |

### 12.17 DES-P17 诊断中心

| 项目 | 内容 |
|---|---|
| 页面目的 | 展示模型诊断、服务健康、依赖状态和运行诊断事件。 |
| 建模入口 | 不直接建模，提供问题定位和跳转修复入口。 |
| 生成模型 | DiagnosticEvent、ServiceHealth、DependencyHealth。 |
| 后端接口 | `GetServiceHealth`、`ListDiagnostics`、`GetDependencyGraph`。 |
| 原型要求 | 必须支持从诊断项跳转到对象、点位、接入、规则、发布或部署页面。 |

### 12.18 DES-P18 智能辅助中心

| 项目 | 内容 |
|---|---|
| 页面目的 | 提供辅助建模、资产推荐、校验解释和诊断解释。 |
| 建模入口 | 生成草稿、解释问题、推荐资产、生成修复建议。 |
| 生成模型 | ModelDraftProposal、ModelFixSuggestion、AssetRecommendation、DiagnosticExplanation。 |
| 后端接口 | `GenerateModelDraft`、`SuggestModelFix`、`RecommendAssets`、`ExplainDiagnosticEvent`。 |
| 原型要求 | 智能辅助结果不得直接写入工程事实源，必须经用户确认并通过模型校验。 |

## 13. 场景到 Designer 建模链路

| 场景建模问题 | Designer 页面 | 输出模型 | 发布包内容 |
|---|---|---|---|
| 场景经验如何复用 | 资产库 / 模板库 / 场景建模 | IndustryTemplatePackage、ScenarioTemplate | 不直接进入；实例化结果进入 |
| 场景中有哪些对象 | 场景建模、对象建模 | ObjectModel | 对象索引和对象属性 |
| 对象之间如何关联 | 关系建模 | ObjectRelationModel | 对象关系和引用关系 |
| 对象有哪些状态和命令 | 点位建模、动作建模 | TagModel、ActionModel | 状态点、命令点、动作定义 |
| 外部数据从哪里来 | 接入映射建模 | AdapterMappingModel | 接入映射和连接引用 |
| 页面如何展示对象 | 页面建模、绑定建模 | PageModel、BindingModel | 页面结构和绑定表达式 |
| 规则如何判断 | 规则与事件建模 | RuleModel | 规则实例和表达式 |
| 事件如何触发 | 规则与事件建模 | EventModel | 事件定义和触发条件 |
| 动作如何形成闭环 | 动作建模、规则与事件建模 | ActionModel、RuleModel、EventModel | 动作路由、互锁和联动关系 |
| 告警如何产生和恢复 | 告警与趋势建模 | AlarmModel | 告警条件、恢复、确认策略 |
| 趋势如何采样 | 告警与趋势建模 | TrendModel | 趋势采样定义 |
| 如何复用经验 | 资产库 / 模板库 | EngineeringAsset、AssetPackage | 资产引用、实例化结果和资产版本 |
| 如何运行 | 发布包中心、部署中心 | ProjectSnapshot、RuntimePackage、DeploymentProfile | 发布包和部署计划 |

## 14. 原型审查规则

Designer 原型审查不以页面数量为唯一依据，必须按以下规则审查：

1. 每个业务场景是否存在模板态或工程态建模入口；
2. 每类对象是否能生成 ObjectModel；
3. 每类状态是否能生成 TagModel；
4. 每类关系是否能生成 ObjectRelationModel 或等价关系结构；
5. 每个页面组件是否能生成 PageModel 和 BindingModel；
6. 每个动作是否能生成 ActionModel，并具备权限、互锁和路由配置；
7. 每个规则、事件和闭环是否能通过图形化条件树、参数化规则模板或状态机建模生成 RuleModel、EventModel 和相关引用；
8. 每个告警和趋势是否能生成 AlarmModel 和 TrendModel；
9. 每种外部数据接入是否能生成 AdapterMappingModel；
10. 每个可复用内容是否能沉淀为 EngineeringAsset、设备套件、行业模板或 AssetPackage；
11. 每个发布流程是否能生成 ProjectSnapshot 和 RuntimePackage；
12. 每个部署流程是否能生成 DeploymentProfile、DeploymentPlan 和 DeploymentRecord；
13. 每个进入 RuntimePackage 的内容是否能追溯到工程态模型；
14. 每个作为部署输入的内容是否与 RuntimePackage 明确关联但不混入运行包本体。

## 15. V1.0 不支持范围

1. Designer V1.0 不支持多人实时协同编辑；
2. Designer V1.0 不支持绕过模型校验直接发布；
3. Designer V1.0 不支持智能辅助结果直接写入工程事实源；
4. Designer V1.0 不支持未登记模型类型的自由扩展；
5. Designer V1.0 不以传统页面数量作为原型完整性判断标准；
6. Designer V1.0 不支持任意脚本进入核心运行链路；
7. Designer V1.0 不把模板库作为独立数据主责服务；
8. Designer V1.0 不要求全部 adapter 类型同时具备投产级实现。

## 16. 修订记录

| 版本号 | 修订内容 | 日期 |
|---|---|---|
| V1.0 | 初次编写 | 2026-07-01 |
