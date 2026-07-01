# Huayan Designer 用户交互设计规格说明书

> 文档类型：用户交互设计规格说明书  
> 文档范围：Huayan Designer 整体用户交互设计与原型覆盖基线  
> 文档状态：评审稿  
> 原型图目录：`docs/huayan/设计文档/原型图/`  
> 上位依据：`docs/huayan/设计器/V1.0/HY-DES-MA-001-Huayan Designer模型与资产建模设计说明书.md`  
> 原型矩阵：`docs/huayan/设计器/V1.0/HY-DES-PR-001-Huayan Designer原型覆盖矩阵与开发清单.md`  

## 1. 文档目的

本文档定义 Huayan Designer 的整体用户交互设计基线，包括产品定位、设计原则、用户角色、DES-M01 ~ DES-M18 信息架构、端到端建模流程、工程状态变化、页面流转关系、现有原型覆盖关系、下一轮新增原型规划、关键交互规则、异常状态和交付输出。

本文档用于指导 Designer 原型设计、交互评审、视觉评审、前端实现、测试验证和用户使用文档编写。

## 2. 产品定位

Huayan Designer 是 Huayan 模型驱动工业应用平台的设计期建模入口，用于面向工业现场构建可运行、可交付、可复用的工业应用工程。

Designer 的核心产物不是单张画面，而是包含场景、对象、关系、点位、页面、绑定、动作、规则、事件、告警、趋势、接入映射、资产引用、校验结果、发布快照、运行发布包和部署输入的完整工程模型。

## 3. 设计原则

| 原则 | 定义 | 交互要求 |
|---|---|---|
| 模型驱动 | 用户操作必须生成、修改或校验明确模型 | 每个页面必须说明建模对象和模型输出 |
| 资产驱动 | 以 EngineeringAsset、AssetPackage、设备套件和行业模板组织复用 | 资产复用与从零建模并存 |
| 模板态 / 工程态分离 | 模板态沉淀可复用经验，工程态构建具体工程事实 | 原型必须明确当前操作是在模板态还是工程态 |
| 设计期 / 运行期分离 | Designer 保存设计期模型，Runtime 解释运行期能力 | 不把工程域服务误解为运行期执行服务 |
| 可视化配置 | 通过图形化建模、表单配置和画布关系表达完成工程配置 | 用户不应被迫编辑底层配置文件 |
| 工业可信交互 | 动作、权限、互锁、确认、审计和发布具备明确约束 | 操作类配置必须具备权限、确认、互锁、路由和反馈表达 |
| 设计即交付 | Designer 输出 ProjectSnapshot、RuntimePackage 和 DeploymentProfile | 发布前必须经过模型校验，不能绕过校验直接生成运行包 |

## 4. 用户角色

| 角色 | 目标 | 典型任务 |
|---|---|---|
| 工程设计人员 | 创建工业应用工程 | 新建工程、组织场景、编辑页面、配置组件和绑定 |
| 系统集成人员 | 对接现场设备和数据 | 建立对象模型、导入点位、配置接入映射、建立对象关系 |
| 运维配置人员 | 配置运行规则 | 配置动作、权限、告警、趋势、规则、事件和闭环 |
| 工程审核人员 | 审核工程可发布性 | 查看校验结果、版本差异、发布快照、部署影响和风险项 |
| 资产管理员 | 管理资产与模板 | 管理 EngineeringAsset、AssetPackage、设备套件、行业模板和资产引用 |
| 管理员 | 管理用户、角色和工程权限 | 管理角色权限、发布权限、资产权限和工程访问 |

## 5. Designer 信息架构

Designer V1.0 信息架构采用 DES-M01 ~ DES-M18 模块体系。

| 模块编码 | Designer 模块 | 主要职责 | 典型模型 |
|---|---|---|---|
| DES-M01 | 工程中心 | 工程创建、工程列表、工程状态、工程归档 | ProjectDocument、ProjectMetadata |
| DES-M02 | 工程总览 | 工程模型摘要、校验状态、发布状态、最近变更 | ProjectModel 摘要 |
| DES-M03 | 场景建模 | 在模板态沉淀行业模板，在工程态组织对象、关系、能力和闭环 | ScenarioTemplate、ScenarioView |
| DES-M04 | 对象建模 | 创建和维护 ObjectModel | ObjectModel |
| DES-M05 | 点位建模 | 创建和维护 TagModel | TagModel |
| DES-M06 | 关系建模 | 创建对象关系、层级关系和引用关系 | ObjectRelationModel |
| DES-M07 | 资产库 / 模板库 | 管理 EngineeringAsset、AssetPackage、设备套件和行业模板 | EngineeringAsset、AssetPackage |
| DES-M08 | 页面建模 | 创建 PageModel 和组件结构 | PageModel |
| DES-M09 | 绑定建模 | 创建 BindingModel | BindingModel |
| DES-M10 | 动作建模 | 创建 ActionModel | ActionModel |
| DES-M11 | 规则与事件建模 | 创建 RuleModel 和 EventModel | RuleModel、EventModel |
| DES-M12 | 告警与趋势建模 | 创建 AlarmModel 和 TrendModel | AlarmModel、TrendModel |
| DES-M13 | 接入映射建模 | 创建 AdapterMappingModel | AdapterMappingModel |
| DES-M14 | 模型校验中心 | 执行模型校验和发布前检查 | ModelValidationResult |
| DES-M15 | 发布包中心 | 生成 ProjectSnapshot 和 RuntimePackage | ProjectSnapshot、RuntimePackage |
| DES-M16 | 部署中心 | 创建 DeploymentProfile 并执行部署计划 | DeploymentProfile、DeploymentPlan |
| DES-M17 | 诊断中心 | 查看模型、发布、运行和依赖诊断 | DiagnosticEvent、ServiceHealth |
| DES-M18 | 智能辅助中心 | 辅助生成模型草稿、修复建议和资产推荐 | ModelDraftProposal、ModelFixSuggestion |

## 6. 端到端建模流程

```mermaid
flowchart TD
  A([打开 Huayan Designer]) --> B[工程中心]
  B --> C{创建方式}
  C -->|空白工程| D[生成 ProjectDocument]
  C -->|行业模板| E[实例化 IndustryTemplatePackage]
  C -->|资产包| F[导入或引用 AssetPackage]
  D --> G[工程总览]
  E --> G
  F --> G
  G --> H[场景建模]
  H --> I[对象建模]
  I --> J[点位建模]
  J --> K[接入映射建模]
  I --> L[关系建模]
  L --> M[页面建模]
  M --> N[绑定建模]
  N --> O[动作建模]
  O --> P[规则与事件建模]
  P --> Q[告警与趋势建模]
  Q --> R[模型校验中心]
  R --> S{校验通过？}
  S -->|否| T[跳转对应建模页面修复]
  T --> R
  S -->|是| U[发布包中心]
  U --> V[生成 ProjectSnapshot]
  V --> W[生成 RuntimePackage]
  W --> X[部署中心]
  X --> Y([生成 DeploymentPlan / DeploymentRecord])
```

## 7. 工程状态机

```mermaid
stateDiagram-v2
  [*] --> 未创建
  未创建 --> 草稿: 新建工程 / 模板实例化
  草稿 --> 建模中: 创建场景、对象、点位、页面
  建模中 --> 待校验: 触发模型校验
  待校验 --> 校验中: 执行校验
  校验中 --> 校验失败: 存在 blocker / error
  校验失败 --> 建模中: 定位并修复
  校验中 --> 校验通过: 无阻断问题
  校验通过 --> 待发布: 生成发布快照前确认
  待发布 --> 生成快照中: 冻结 ProjectSnapshot
  生成快照中 --> 快照完成
  快照完成 --> 生成运行包中: Build RuntimePackage
  生成运行包中 --> 发布包完成
  发布包完成 --> 待部署
  待部署 --> 部署中: Execute DeploymentPlan
  部署中 --> 部署失败
  部署失败 --> 待部署
  部署中 --> 已部署
  已部署 --> 已归档
```

## 8. 页面流转关系

```mermaid
flowchart LR
  Project[工程中心] --> Overview[工程总览]
  Project --> Template[模板库]
  Template --> Asset[资产库 / 模板库]
  Overview --> Scene[场景建模]
  Scene --> Object[对象建模]
  Object --> Tag[点位建模]
  Object --> Relation[关系建模]
  Tag --> Adapter[接入映射建模]
  Object --> Page[页面建模]
  Page --> Inspector[属性检查器]
  Inspector --> Binding[绑定建模]
  Binding --> Action[动作建模]
  Action --> Rule[规则与事件建模]
  Rule --> AlarmTrend[告警与趋势建模]
  AlarmTrend --> Validation[模型校验中心]
  Adapter --> Validation
  Validation --> Version[版本对比]
  Version --> Package[发布包中心]
  Package --> Deploy[部署中心]
  Validation --> Diagnostic[诊断中心]
  Diagnostic --> Object
  Diagnostic --> Tag
  Diagnostic --> Rule
  Diagnostic --> Adapter
  Diagnostic --> Package
  AI[智能辅助中心] --> Scene
  AI --> Object
  AI --> Binding
  AI --> Validation
```

## 9. 原型图归档与覆盖关系

现有 15 张原型作为 Designer 工程主流程和视觉风格基线继续保留，下一轮在此基础上增强建模入口并补齐新增 P0 / P1 原型。

### 9.1 现有原型

| 序号 | 页面 | 原型图 | 对应 DES 模块 | 处理方式 |
|---:|---|---|---|---|
| 1 | 工程总览 | `./原型图/01-工程总览.png` | DES-M01、DES-M02 | 保留并增强 |
| 2 | 模板库 | `./原型图/02-模板库.png` | DES-M01、DES-M07 | 保留并增强 |
| 3 | 设备与组件库 | `./原型图/03-设备与组件库.png` | DES-M07 | 保留并增强 |
| 4 | 工程资源树 | `./原型图/04-工程资源树.png` | DES-M02、DES-M03、DES-M04 | 保留并增强 |
| 5 | 设备对象建模 | `./原型图/05-设备对象建模.png` | DES-M04 | 保留并增强 |
| 6 | 点表导入与字段映射 | `./原型图/06-点表导入与字段映射.png` | DES-M05、DES-M13 | 保留并增强 |
| 7 | 页面编辑器 | `./原型图/07-页面编辑器.png` | DES-M08 | 保留并增强 |
| 8 | 属性检查器 | `./原型图/08-属性检查器.png` | DES-M08、DES-M09 | 保留并增强 |
| 9 | 绑定与动作编辑器 | `./原型图/09-绑定与动作编辑器.png` | DES-M09、DES-M10 | 保留并增强 |
| 10 | 数据流与事件流工作台 | `./原型图/10-数据流与事件流工作台.png` | DES-M06、DES-M11 | 保留并增强 |
| 11 | 权限与角色 | `./原型图/11-权限与角色.png` | DES-M10、DES-M15 | 保留并增强 |
| 12 | AI 辅助设计 | `./原型图/12-AI辅助设计.png` | DES-M18 | 保留并增强 |
| 13 | 校验诊断 | `./原型图/13-校验诊断.png` | DES-M14、DES-M17 | 保留并增强 |
| 14 | 版本对比 | `./原型图/14-版本对比.png` | DES-M15 | 保留并增强 |
| 15 | 发布与部署 | `./原型图/15-发布与部署.png` | DES-M15、DES-M16 | 保留并增强 |

### 9.2 新增原型规划

以下原型为下一轮开发规划，文件生成后归档到 `docs/huayan/设计文档/原型图/`。

| 新序号 | 新增原型 | 对应 DES 模块 | 优先级 | 目的 |
|---:|---|---|---|---|
| 16 | 16-场景建模工作台.png | DES-M03 | P0 | 支撑模板态 / 工程态场景建模 |
| 17 | 17-资产与模板管理中心.png | DES-M07 | P0 | 支撑 EngineeringAsset、AssetPackage、设备套件、行业模板管理 |
| 18 | 18-规则与事件建模工作台.png | DES-M11 | P0 | 支撑图形化条件树、参数化规则模板和事件闭环 |
| 19 | 19-告警与趋势建模中心.png | DES-M12 | P1 | 支撑 AlarmModel、TrendModel 建模 |
| 20 | 20-接入映射建模中心.png | DES-M13 | P0 | 支撑 AdapterMappingModel 与接入映射校验 |
| 21 | 21-诊断中心.png | DES-M17 | P1 | 支撑模型、发布、运行和依赖诊断 |

## 10. 关键页面交互规则

| 场景 | 交互规则 |
|---|---|
| 工程创建 | 用户可从空白工程、行业模板、资产包进入，必须记录模板来源和资产引用 |
| 模板态建模 | 模板态产物不直接作为工程事实，必须实例化后进入 ProjectModel |
| 工程态建模 | 工程态产物属于 ProjectDocument 和 ProjectModel，由工程域服务管理 |
| 场景建模 | 必须提供“场景 → 对象 → 关系 → 能力 → 事件 → 闭环”的可视化建模路径 |
| 对象建模 | 必须支持对象模板、设备套件实例化、对象层级和对象关系入口 |
| 点位建模 | 必须支持状态点、命令点、计算点、派生点、归属对象和归档策略 |
| 接入映射 | V1.0 必须支持模拟接入、REST、MQTT、Modbus TCP 的建模表达 |
| 页面建模 | 页面组件必须生成 PageModel、资源引用和绑定入口 |
| 绑定建模 | 必须支持绑定源、目标属性、表达式、质量码和异常提示 |
| 动作建模 | 动作必须配置参数、权限点、互锁规则引用、动作路由和确认策略 |
| 规则与事件 | V1.0 采用图形化条件树 + 参数化规则模板，不开放任意脚本 |
| 告警与趋势 | 必须支持告警等级、确认、抑制、联动动作和趋势采样窗口 |
| 模型校验 | 发布前必须完成模型校验，blocker 和 error 必须阻断发布 |
| 发布包生成 | 发布包中心生成 ProjectSnapshot、RuntimePackage 和 RuntimePackageManifest |
| 部署执行 | 部署中心使用 DeploymentProfile 生成 DeploymentPlan，不把部署配置混入 RuntimePackage 本体 |
| 智能辅助 | 智能辅助结果不得直接写入工程事实源，必须经用户确认并通过模型校验 |

## 11. 空态、错误态与阻断态

| 场景 | 状态说明 | 用户操作 |
|---|---|---|
| 无工程 | 用户首次打开 Designer | 新建空白工程、选择行业模板、导入资产包 |
| 无模板 | 模板库筛选无结果 | 清除筛选、导入资产包、创建行业模板 |
| 无资产 | 资产库无匹配资产 | 清除筛选、创建资产、导入资产包 |
| 无场景 | 工程尚未建立场景视图 | 新建场景视图或从场景模板实例化 |
| 无对象 | 场景中未创建对象 | 新建对象、从对象模板创建、从设备套件实例化 |
| 无点位 | 对象缺少状态点或命令点 | 新建点位、导入点位、从接入映射生成点位 |
| 无接入映射 | 点位未关联外部数据源 | 创建接入映射或使用模拟接入 |
| 无页面 | 工程尚未创建页面 | 新建页面或从页面模板实例化 |
| 无绑定 | 组件未绑定模型数据 | 打开绑定建模或使用智能辅助建议 |
| 无规则 | 动作或闭环缺少规则 | 打开规则与事件建模 |
| 无校验结果 | 尚未执行模型校验 | 执行模型校验 |

发布阻断条件包括：工程无可运行页面、关键对象缺少点位、组件缺少必需绑定、动作缺少权限或互锁配置、接入映射引用未启用 adapter、规则表达无效、RuntimePackage 生成失败、DeploymentProfile 缺失。

## 12. 工程生成物

```text
Huayan Designer 输出
├── ProjectDocument
├── ProjectModel
│   ├── ScenarioView
│   ├── ObjectModel
│   ├── ObjectRelationModel
│   ├── TagModel
│   ├── PageModel
│   ├── BindingModel
│   ├── ActionModel
│   ├── RuleModel
│   ├── EventModel
│   ├── AlarmModel
│   ├── TrendModel
│   └── AdapterMappingModel
├── EngineeringAsset 引用
├── AssetPackage 引用
├── ModelValidationResult
├── ProjectSnapshot
├── RuntimePackage
├── RuntimePackageManifest
├── DeploymentProfile
├── DeploymentPlan
└── DeploymentRecord
```

## 13. Designer 与运行侧交接关系

```mermaid
flowchart LR
  A[Huayan Designer] --> B[ProjectDocument / ProjectModel]
  B --> C[ModelValidationResult]
  C --> D[ProjectSnapshot]
  D --> E[RuntimePackage]
  E --> F[DeploymentProfile]
  F --> G[DeploymentPlan]
  G --> H[Huayan Runtime / Adapter 服务加载]
  H --> I[现场可用工业应用]
```

| 系统 | 用户视角职责 |
|---|---|
| Huayan Designer | 设计工程、建模对象、配置规则、沉淀资产、校验工程、生成发布包和部署输入 |
| Huayan Runtime | 加载运行发布包，解释模型，执行绑定、动作、规则、告警、趋势和接入映射 |
| Adapter 服务 | 按 AdapterMappingModel 解释协议和外部数据接入 |

## 14. 原型评审检查项

| 检查项 | 要求 |
|---|---|
| 建模任务 | 每个页面必须明确用户完成的建模任务 |
| 模型输出 | 每个页面必须明确生成或修改的模型对象 |
| 模板态 / 工程态 | 涉及资产和模板时必须区分模板态与工程态 |
| 设计期 / 运行期 | 必须避免把设计期模型服务误解为运行期执行服务 |
| 运行包边界 | 必须明确进入运行包本体、资产引用、部署输入或仅设计期存在 |
| 校验入口 | 页面应能触发校验或展示校验状态 |
| 问题跳转 | 诊断和校验问题必须能跳回具体建模页面 |
| 资产复用 | 可复用内容必须能沉淀为 EngineeringAsset 或 AssetPackage |
| 从零建模 | 不能只支持选择现成模板，必须支持从零创建模型 |
| 智能辅助边界 | 智能辅助建议必须确认和校验后才可写入工程事实源 |

## 15. 文档维护规则

1. 新增 Designer 原型必须归入 DES-M01 ~ DES-M18 模块体系。
2. 修改 Designer 原型必须同步更新对应建模对象、模型输出和服务边界。
3. 调整用户流程必须同步更新端到端建模流程和页面流转图。
4. 原型图归档于 `docs/huayan/设计文档/原型图/`。
5. 本文档不加入具体开发工期，但必须为前端开发和原型评审提供依据。
6. PNG 原型图不得作为整页背景贴图。
7. 新增 Huayan 正式设计文档优先归档在 `docs/huayan/设计器/V1.0/` 或 `docs/huayan/设计文档/` 目录体系下。

## 16. 设计结论

Huayan Designer 的用户交互设计已经从“页面编辑流程”升级为“模型与资产建模闭环”。

Designer V1.0 交互设计必须覆盖工程中心、场景建模、对象建模、点位建模、关系建模、资产库 / 模板库、页面建模、绑定建模、动作建模、规则与事件建模、告警与趋势建模、接入映射建模、模型校验中心、发布包中心、部署中心、诊断中心和智能辅助中心。

现有 15 张原型继续作为视觉风格和工程主流程基线，下一轮原型开发按 HY-DES-PR-001 补齐 16 ~ 21 号新增原型，并增强现有 P0 页面，保证 Designer 从业务场景到工程模型、资产模型、发布包和部署输入形成完整闭环。
