# hy-service-engineering-project 服务设计说明书

> Status: review-draft  
> Service: `hy-service-engineering-project`  
> Category: `engineering`  
> Owner: Project Owner  
> Language: 标准 C++20  
> Last Updated: 2026-07-01

---

## 1. 文档目的

本文档用于定义 `hy-service-engineering-project` 的服务定位、设计目标、职责边界、功能组成、服务交互、数据归属、核心流程、配置要求、诊断要求、安全要求和版本兼容要求。

本文档作为 `hy-service-engineering-project` 后续接口设计、数据设计、编码实现、测试验证和运维部署的设计依据。

## 2. 文档目标

本文档目标包括：

1. 明确 `hy-service-engineering-project` 在 Huayan 后台服务体系中的架构位置；
2. 明确工程模型服务的核心职责和职责边界；
3. 明确工程模型服务对外提供的方法、事件和消息；
4. 明确工程模型服务交互涉及的数据对象；
5. 明确工程模型服务拥有、读取、写入和发布的数据；
6. 明确工程模型服务与工程资产服务、发布包服务、版本治理服务、资源存储服务、权限服务、审计服务之间的依赖关系；
7. 明确工程创建、模型保存、模型校验、资产引用、发布快照生成等主要流程；
8. 明确工程模型服务的配置、健康检查、诊断、权限、审计和版本兼容要求。

## 3. 适用范围

本文档适用于 `hy-service-engineering-project` 的架构设计、详细设计、接口设计、编码实现、测试验证、运维部署和后续维护。

## 4. 术语与缩略语

| 术语 | 说明 |
|---|---|
| `ProjectDocument` | 工程事实源，保存当前工程完整模型、资产引用、版本信息和发布相关元数据。 |
| `ProjectModel` | 当前工程模型集合，包含对象、点位、页面、绑定、动作、规则、告警、趋势、接入映射等工程实例。 |
| `ProjectMetadata` | 工程摘要信息，包括工程 ID、名称、版本、创建人、更新时间、状态等。 |
| `ProjectRevision` | 工程修订版本，用于乐观并发控制、回滚和发布快照追溯。 |
| `ProjectSnapshot` | 工程发布快照，是发布包服务使用的冻结工程模型视图。 |
| `ModelValidationResult` | 模型校验结果，包含阻断项、错误、警告、建议和校验摘要。 |
| `EngineeringAsset` | 工程资产，可复用的对象模板、页面模板、规则模板、告警模板等。 |
| `AssetPackage` | 可导入、可导出、可版本化、可复用的工程资产集合。 |
| `RuntimePackage` | 工程模型、工程资产、版本信息和部署信息形成的可运行发布包。 |
| `DeploymentProfile` | 描述运行环境、服务实例、节点、配置和部署形态的部署配置。 |

## 5. 相关文档

| 文档 | 关系 |
|---|---|
| `docs/huayan/微服务架构/` | 提供服务分类、命名、总体边界。 |
| `docs/huayan/微服务架构/04-目标态微服务清单.md` | 定义 `hy-service-engineering-project` 的目标态服务定位。 |
| `docs/huayan/微服务架构/05-服务边界与数据归属.md` | 定义 `ProjectDocument`、`ProjectModel` 等数据归属。 |
| `docs/huayan/模型与资产/` | 提供工程模型、工程资产、资产包和发布包的模型定义。 |
| `docs/huayan/接口与契约/` | 提供 API、事件、消息、配置的字段级定义。 |
| `docs/huayan/交付部署/` | 提供部署、升级、回滚要求。 |
| `docs/huayan/评审与归档/` | 提供设计评审和归档记录。 |

## 6. 服务基本信息

| 项目 | 内容 |
|---|---|
| 服务名称 | `hy-service-engineering-project` |
| 服务中文名 | 工程模型服务 |
| 服务类别 | `engineering` |
| 服务类型 | 后台微服务 |
| 运行形态 | 独立后台进程 |
| 默认开发语言 | 标准 C++20 |
| 是否允许依赖 Qt | 否 |
| 是否核心链路服务 | 是 |
| 主要调用方 | `hy-designer`、`hy-service-engineering-package`、`hy-service-engineering-deployment` |
| 主要依赖服务 | `hy-service-engineering-asset`、`hy-service-governance-version`、`hy-service-storage-resource`、`hy-service-security-permission`、`hy-service-governance-audit`、`hy-service-diagnostics-health` |
| 主要数据对象 | `ProjectDocument`、`ProjectModel`、`ProjectMetadata`、`ProjectRevision`、`ProjectSnapshot`、`ModelValidationResult` |

## 7. 架构上下文

### 7.1 上下文关系

```text
hy-designer
→ hy-service-engineering-project
→ hy-service-engineering-package
→ hy-service-engineering-deployment
→ hy-service-runtime-engine
```

工程模型服务处于工程建模链路的中心位置，上游主要接收工程设计端的模型编辑、保存、校验、引用资产等请求，下游向发布包服务提供可冻结、可校验、可追溯的工程模型快照。

### 7.2 上游调用方

| 上游对象 | 类型 | 调用内容 | 说明 |
|---|---|---|---|
| `hy-designer` | 应用进程 | 创建工程、读取工程、保存模型、校验模型、引用资产、生成发布输入 | 工程设计端是本服务主要调用方。 |
| `hy-service-engineering-package` | 后台微服务 | 请求工程发布快照 | 发布包服务不直接读取工程存储，只通过本服务获取冻结快照。 |
| `hy-service-engineering-deployment` | 后台微服务 | 查询工程发布状态和部署关联信息 | 部署服务只读取与部署相关的工程元数据和发布记录。 |
| `hy-service-intelligence-assistant` | 后台微服务 | 提交模型草稿或修复建议 | 智能辅助服务只能提交草稿或建议，不能绕过校验直接修改工程事实。 |

### 7.3 下游依赖方

| 下游对象 | 类型 | 依赖内容 | 说明 |
|---|---|---|---|
| `hy-service-engineering-asset` | 后台微服务 | 查询资产、模板、资产包、资产版本 | 工程引用资产时需要解析资产和版本。 |
| `hy-service-governance-version` | 后台微服务 | 校验模型版本、资产版本、发布版本兼容性 | 工程保存、校验、发布前需要检查版本关系。 |
| `hy-service-storage-resource` | 后台微服务 | 读取和引用页面资源、图片、图标、附件、导入文件 | 本服务管理资源引用关系，不直接承担底层资源存储。 |
| `hy-service-security-permission` | 后台微服务 | 校验工程创建、修改、删除、发布、导入导出权限 | 写操作和关键操作必须经过授权。 |
| `hy-service-governance-audit` | 后台微服务 | 记录工程变更、资产引用、发布快照、删除等审计记录 | 关键工程操作必须可追溯。 |
| `hy-service-diagnostics-health` | 后台微服务 | 上报服务健康、模型校验异常、资源引用异常 | 用于诊断工程建模和发布前问题。 |

### 7.4 数据流入与流出

| 流向 | 数据对象 | 来源 / 目标 | 说明 |
|---|---|---|---|
| 流入 | `CreateProjectRequest` | `hy-designer` | 创建空白工程或基于资产包创建工程。 |
| 流入 | `ProjectModelPatch` | `hy-designer` | 工程模型增量修改。 |
| 流入 | `AssetReferenceRequest` | `hy-designer` | 工程引用资产或资产包。 |
| 流入 | `ModelDraftProposal` | `hy-service-intelligence-assistant` | 智能辅助生成的模型草稿。 |
| 流出 | `ProjectDocument` | `hy-designer` | 工程设计端读取工程事实源。 |
| 流出 | `ModelValidationResult` | `hy-designer`、`hy-service-engineering-package` | 模型校验结果。 |
| 流出 | `ProjectSnapshot` | `hy-service-engineering-package` | 发布包服务生成运行发布包的输入。 |
| 流出 | `ProjectChangedEvent` | `hy-service-governance-version`、`hy-service-governance-audit`、`hy-service-diagnostics-health` | 工程变更事件。 |

### 7.5 控制流与事件流

| 类型 | 内容 | 说明 |
|---|---|---|
| 控制流 | 创建工程 | 由 `hy-designer` 发起，写入工程事实源。 |
| 控制流 | 保存模型 | 由 `hy-designer` 发起，执行版本检查和模型结构校验。 |
| 控制流 | 校验工程 | 由 `hy-designer` 或发布包服务发起，生成校验结果。 |
| 控制流 | 生成发布快照 | 由发布包服务发起，冻结指定工程版本。 |
| 事件流 | `ProjectCreated` | 工程创建成功后发布。 |
| 事件流 | `ProjectUpdated` | 工程模型变更成功后发布。 |
| 事件流 | `ProjectValidated` | 工程模型校验完成后发布。 |
| 事件流 | `ProjectSnapshotGenerated` | 工程发布快照生成完成后发布。 |

## 8. 服务定位与设计目标

### 8.1 服务定位

`hy-service-engineering-project` 是 Huayan 工程建模与交付域的核心后台服务，负责管理当前工程事实源和工程模型实例。

本服务承载当前工程中的对象模型、点位模型、页面模型、绑定模型、动作模型、规则模型、告警模型、趋势模型、接入映射模型、权限点引用、资产引用和发布前模型快照。

本服务只管理工程事实和工程模型，不执行运行态逻辑，不连接现场协议，不保存实时值，不承担长期历史归档，不管理可复用资产包的主数据。

### 8.2 设计目标

| 目标编号 | 设计目标 | 说明 |
|---|---|---|
| G-001 | 工程事实源统一 | 当前工程事实由本服务统一管理，避免工程模型散落在多个服务中。 |
| G-002 | 支持空白工程建模 | 用户不依赖任何内置场景也能创建完整工程模型。 |
| G-003 | 支持资产引用 | 工程可以引用工程资产和资产包，但资产主数据归工程资产服务。 |
| G-004 | 支持模型校验 | 工程保存、发布前必须具备结构校验、引用校验、版本兼容校验能力。 |
| G-005 | 支持发布快照 | 为发布包服务提供冻结、可追溯、可校验的工程模型快照。 |
| G-006 | 支持版本演进 | 工程模型、资产引用和发布快照必须具备版本记录和兼容判断。 |
| G-007 | 支持审计追溯 | 工程创建、修改、删除、导入、导出、快照生成等关键操作必须审计。 |
| G-008 | 保持核心通用 | 不绑定具体行业、具体场景、具体业务对象或具体业务流程。 |

## 9. 服务职责与边界

### 9.1 服务职责

| 职责编号 | 职责 | 说明 |
|---|---|---|
| R-001 | 工程创建与基本信息管理 | 创建空白工程、维护工程名称、描述、版本、状态、创建人、更新时间等元数据。 |
| R-002 | ProjectDocument 管理 | 保存、读取、更新当前工程事实源。 |
| R-003 | ProjectModel 管理 | 管理当前工程中的对象、点位、页面、绑定、动作、规则、告警、趋势、接入映射等模型实例。 |
| R-004 | 工程资产引用管理 | 记录当前工程引用的资产、模板和资产包版本，不管理资产主数据。 |
| R-005 | 工程模型校验 | 执行结构校验、引用校验、类型校验、规则可执行性校验、接入映射校验、版本兼容校验。 |
| R-006 | 工程修订版本管理 | 维护工程修订版本、变更摘要、乐观锁版本号和快照生成依据。 |
| R-007 | 发布快照生成 | 按指定工程版本生成 `ProjectSnapshot`，作为发布包服务输入。 |
| R-008 | 工程导入导出入口 | 提供工程导入导出能力入口，底层资源读写由资源存储服务承担。 |
| R-009 | 权限与审计协同 | 对关键操作调用权限服务，并向审计服务提交操作记录。 |
| R-010 | 诊断协同 | 上报模型异常、资产引用异常、资源引用异常和校验阻断项。 |

### 9.2 职责边界

| 边界编号 | 边界内容 | 归属对象 |
|---|---|---|
| B-001 | 可复用资产、模板、资产包主数据管理 | `hy-service-engineering-asset` |
| B-002 | 图片、图标、附件、导入文件、资源包的底层存储 | `hy-service-storage-resource` |
| B-003 | 运行态实时值、质量码、时间戳、失效状态 | `hy-service-runtime-state` |
| B-004 | 运行规则解释执行 | `hy-service-runtime-rule` |
| B-005 | 动作执行、互锁调用、执行路由、确认和超时处理 | `hy-service-runtime-action` |
| B-006 | 告警状态计算、恢复、确认、抑制 | `hy-service-runtime-alarm` |
| B-007 | 实时趋势缓存和短周期采样 | `hy-service-runtime-trend` |
| B-008 | 发布包生成和运行包 Manifest 管理 | `hy-service-engineering-package` |
| B-009 | 部署节点、服务实例、升级回滚 | `hy-service-engineering-deployment` |
| B-010 | 用户、角色、会话管理 | `hy-service-security-identity` |
| B-011 | 权限策略和授权判断 | `hy-service-security-permission` |
| B-012 | 审计记录存储和追溯查询 | `hy-service-governance-audit` |
| B-013 | 模型版本、资产版本、发布版本兼容关系 | `hy-service-governance-version` |
| B-014 | 外部协议连接和数据采集 | `hy-service-adapter-*` |

### 9.3 约束条件

| 约束编号 | 约束内容 | 说明 |
|---|---|---|
| C-001 | 不得依赖 Qt | 后台服务统一使用标准 C++20，不依赖图形框架。 |
| C-002 | 不得保存运行态实时值 | 实时值属于运行状态服务。 |
| C-003 | 不得直接访问现场协议 | 外部协议接入属于 adapter 服务。 |
| C-004 | 不得管理资产包主数据 | 资产包主数据属于工程资产服务。 |
| C-005 | 不得绕过权限服务 | 创建、修改、删除、导入、导出、快照生成等关键操作必须校验权限。 |
| C-006 | 不得绕过审计服务 | 关键工程操作必须产生审计记录。 |
| C-007 | 不得绑定具体行业、场景、业务对象或业务流程 | 工程模型服务只管理通用模型结构。 |
| C-008 | 不得静默接受未知模型语义 | 对未知模型版本或未知语义必须警告、阻断或进入迁移流程。 |

## 10. 服务状态与生命周期

### 10.1 服务状态

| 状态 | 说明 | 是否对外服务 |
|---|---|---:|
| `NotStarted` | 服务未启动 | 否 |
| `Starting` | 服务启动中 | 否 |
| `Initializing` | 加载配置、初始化工程索引、检查依赖 | 否 |
| `Ready` | 初始化完成，可接受请求 | 是 |
| `Running` | 正常运行 | 是 |
| `Degraded` | 资源存储、资产服务、版本服务等依赖部分异常 | 部分 |
| `Stopping` | 正在停止，拒绝新写入请求 | 否 |
| `Stopped` | 已停止 | 否 |
| `Failed` | 工程存储不可用、索引损坏、关键配置缺失等不可恢复错误 | 否 |
| `Maintenance` | 维护状态，例如工程迁移、索引重建 | 部分 |

### 10.2 生命周期处理

| 生命周期阶段 | 触发条件 | 行为 | 异常处理 |
|---|---|---|---|
| 启动 | 进程启动 | 加载服务配置、检查工程存储目录、初始化工程索引、连接依赖服务 | 失败则进入 `Failed` 并上报诊断事件。 |
| 就绪 | 初始化完成 | 开放读写接口和健康检查 | 若依赖非关键异常，进入 `Degraded`。 |
| 降级 | 资产服务、版本服务、资源服务等依赖异常 | 保留工程读取能力，限制资产引用、版本校验、快照生成等能力 | 上报降级状态和诊断事件。 |
| 停止 | 收到停止信号 | 拒绝新写入请求，等待正在执行的保存、校验、快照任务完成，刷写索引 | 超时后执行安全停止策略。 |
| 失败 | 工程存储不可写、索引损坏不可恢复 | 阻断写入，保留诊断接口 | 通知诊断服务并等待人工或工具修复。 |

## 11. 服务交互设计

### 11.1 交互对象

| 交互对象 | 类型 | 交互方向 | 说明 |
|---|---|---|---|
| `hy-designer` | 应用进程 | 调用本服务 | 工程创建、编辑、保存、校验、导入、导出、资产引用。 |
| `hy-service-engineering-package` | 后台微服务 | 调用本服务 | 请求工程发布快照。 |
| `hy-service-engineering-asset` | 后台微服务 | 本服务调用 | 查询资产、模板、资产包和资产版本。 |
| `hy-service-governance-version` | 后台微服务 | 本服务调用 | 校验模型、资产、发布相关版本兼容关系。 |
| `hy-service-storage-resource` | 后台微服务 | 本服务调用 | 解析和校验资源引用。 |
| `hy-service-security-permission` | 后台微服务 | 本服务调用 | 校验工程操作权限。 |
| `hy-service-governance-audit` | 后台微服务 | 本服务发布事件 / 调用 | 记录工程操作审计。 |
| `hy-service-diagnostics-health` | 后台微服务 | 本服务发布诊断事件 | 上报服务健康、模型异常和资源引用异常。 |

### 11.2 对外方法清单

| 方法名称 | 交互方式 | 调用方 | 请求数据 | 响应数据 | 权限要求 | 是否审计 | 契约文件 | 说明 |
|---|---|---|---|---|---|---|---|---|
| `CreateProject` | 同步 API | `hy-designer` | `CreateProjectRequest` | `ProjectSummary` | `project:create` | 是 | `docs/huayan/接口与契约/engineering/project/CreateProject.yaml` | 创建空白工程或基于资产包创建工程。 |
| `ListProjects` | 同步 API | `hy-designer` | `ListProjectsRequest` | `ProjectList` | `project:read` | 否 | `docs/huayan/接口与契约/engineering/project/ListProjects.yaml` | 查询工程列表。 |
| `GetProject` | 同步 API | `hy-designer` | `GetProjectRequest` | `ProjectDocument` | `project:read` | 否 | `docs/huayan/接口与契约/engineering/project/GetProject.yaml` | 读取工程事实源。 |
| `UpdateProjectModel` | 同步 API | `hy-designer` | `UpdateProjectModelRequest` | `ProjectUpdateResult` | `project:update` | 是 | `docs/huayan/接口与契约/engineering/project/UpdateProjectModel.yaml` | 保存工程模型变更。 |
| `ValidateProject` | 同步 API | `hy-designer`、`hy-service-engineering-package` | `ValidateProjectRequest` | `ModelValidationResult` | `project:validate` | 是 | `docs/huayan/接口与契约/engineering/project/ValidateProject.yaml` | 执行工程模型校验。 |
| `AddAssetReference` | 同步 API | `hy-designer` | `AddAssetReferenceRequest` | `AssetReferenceResult` | `project:update` | 是 | `docs/huayan/接口与契约/engineering/project/AddAssetReference.yaml` | 添加资产或资产包引用。 |
| `RemoveAssetReference` | 同步 API | `hy-designer` | `RemoveAssetReferenceRequest` | `AssetReferenceResult` | `project:update` | 是 | `docs/huayan/接口与契约/engineering/project/RemoveAssetReference.yaml` | 移除资产或资产包引用。 |
| `GenerateProjectSnapshot` | 同步 API / 文件契约 | `hy-service-engineering-package` | `GenerateProjectSnapshotRequest` | `ProjectSnapshot` | 系统内部 | 是 | `docs/huayan/接口与契约/engineering/project/GenerateProjectSnapshot.yaml` | 生成发布包服务使用的冻结工程快照。 |
| `ImportProject` | 文件契约 / 同步 API | `hy-designer` | `ImportProjectRequest` | `ProjectImportResult` | `project:import` | 是 | `docs/huayan/接口与契约/engineering/project/ImportProject.yaml` | 导入工程。 |
| `ExportProject` | 文件契约 / 同步 API | `hy-designer` | `ExportProjectRequest` | `ProjectExportResult` | `project:export` | 是 | `docs/huayan/接口与契约/engineering/project/ExportProject.yaml` | 导出工程。 |
| `ArchiveProject` | 同步 API | `hy-designer` | `ArchiveProjectRequest` | `ProjectArchiveResult` | `project:archive` | 是 | `docs/huayan/接口与契约/engineering/project/ArchiveProject.yaml` | 归档工程。 |

### 11.3 请求数据对象

| 数据对象 | 用途 | 说明 |
|---|---|---|
| `CreateProjectRequest` | 创建工程请求 | 包含工程名称、描述、初始化方式、资产包引用、创建人信息。 |
| `ListProjectsRequest` | 工程列表查询请求 | 包含分页、过滤条件、状态条件。 |
| `GetProjectRequest` | 工程读取请求 | 包含工程 ID、目标版本、读取范围。 |
| `UpdateProjectModelRequest` | 工程模型更新请求 | 包含工程 ID、基线版本、模型变更集、操作人。 |
| `ValidateProjectRequest` | 工程校验请求 | 包含工程 ID、校验范围、校验级别、目标发布上下文。 |
| `AddAssetReferenceRequest` | 添加资产引用请求 | 包含资产 ID、资产版本、引用位置、兼容要求。 |
| `RemoveAssetReferenceRequest` | 移除资产引用请求 | 包含资产引用 ID、影响范围确认。 |
| `GenerateProjectSnapshotRequest` | 发布快照生成请求 | 包含工程 ID、目标工程版本、快照策略、发布上下文。 |
| `ImportProjectRequest` | 工程导入请求 | 包含导入文件引用、覆盖策略、版本迁移策略。 |
| `ExportProjectRequest` | 工程导出请求 | 包含导出范围、资源打包策略、脱敏策略。 |
| `ArchiveProjectRequest` | 工程归档请求 | 包含工程 ID、归档原因、归档人。 |

### 11.4 响应数据对象

| 数据对象 | 用途 | 说明 |
|---|---|---|
| `ProjectSummary` | 工程摘要 | 用于创建结果、列表展示、引用选择。 |
| `ProjectList` | 工程列表 | 包含工程摘要集合和分页信息。 |
| `ProjectDocument` | 工程事实源 | 当前工程完整模型。 |
| `ProjectUpdateResult` | 工程更新结果 | 包含新版本号、变更摘要、校验提示。 |
| `ModelValidationResult` | 模型校验结果 | 包含阻断项、错误、警告、建议和校验摘要。 |
| `AssetReferenceResult` | 资产引用结果 | 包含引用状态、版本兼容结果、影响范围。 |
| `ProjectSnapshot` | 工程快照 | 发布包服务使用的冻结工程模型视图。 |
| `ProjectImportResult` | 工程导入结果 | 包含导入工程 ID、迁移结果、错误与警告。 |
| `ProjectExportResult` | 工程导出结果 | 包含导出文件引用、导出摘要。 |
| `ProjectArchiveResult` | 工程归档结果 | 包含归档状态和归档记录。 |

### 11.5 事件清单

| 事件名称 | 触发条件 | 事件数据 | 消费方 | 契约文件 | 说明 |
|---|---|---|---|---|---|
| `ProjectCreated` | 工程创建成功 | `ProjectCreatedEvent` | `governance-audit`、`governance-version` | `docs/huayan/接口与契约/events/engineering/ProjectCreated.yaml` | 工程创建事件。 |
| `ProjectUpdated` | 工程模型保存成功 | `ProjectUpdatedEvent` | `governance-audit`、`governance-version`、`diagnostics-health` | `docs/huayan/接口与契约/events/engineering/ProjectUpdated.yaml` | 工程更新事件。 |
| `ProjectValidated` | 工程模型校验完成 | `ProjectValidatedEvent` | `hy-designer`、`engineering-package`、`diagnostics-health` | `docs/huayan/接口与契约/events/engineering/ProjectValidated.yaml` | 模型校验完成事件。 |
| `ProjectSnapshotGenerated` | 发布快照生成完成 | `ProjectSnapshotGeneratedEvent` | `engineering-package`、`governance-audit`、`governance-version` | `docs/huayan/接口与契约/events/engineering/ProjectSnapshotGenerated.yaml` | 快照生成事件。 |
| `ProjectAssetReferenceChanged` | 工程资产引用发生变化 | `ProjectAssetReferenceChangedEvent` | `governance-version`、`diagnostics-health` | `docs/huayan/接口与契约/events/engineering/ProjectAssetReferenceChanged.yaml` | 资产引用变化事件。 |
| `ProjectArchived` | 工程归档成功 | `ProjectArchivedEvent` | `governance-audit`、`governance-version` | `docs/huayan/接口与契约/events/engineering/ProjectArchived.yaml` | 工程归档事件。 |

### 11.6 事件数据对象

| 数据对象 | 用途 | 说明 |
|---|---|---|
| `ProjectCreatedEvent` | 工程创建通知 | 包含工程 ID、创建人、创建时间、初始版本。 |
| `ProjectUpdatedEvent` | 工程变更通知 | 包含工程 ID、旧版本、新版本、变更范围、操作人。 |
| `ProjectValidatedEvent` | 校验完成通知 | 包含工程 ID、版本、校验等级、阻断项数量、错误数量、警告数量。 |
| `ProjectSnapshotGeneratedEvent` | 快照生成通知 | 包含工程 ID、快照 ID、工程版本、生成时间、调用方。 |
| `ProjectAssetReferenceChangedEvent` | 资产引用变化通知 | 包含工程 ID、资产引用 ID、资产版本、变更类型。 |
| `ProjectArchivedEvent` | 工程归档通知 | 包含工程 ID、归档人、归档时间、归档原因。 |

### 11.7 错误返回

| 错误码 | 错误类型 | 说明 | 处理建议 |
|---|---|---|---|
| `PROJECT_NOT_FOUND` | 数据错误 | 工程不存在。 | 提示用户检查工程 ID 或刷新工程列表。 |
| `PROJECT_VERSION_CONFLICT` | 数据错误 | 保存时工程版本不一致。 | 重新加载、合并变更或放弃本地修改。 |
| `PROJECT_MODEL_INVALID` | 数据错误 | 工程模型结构非法。 | 返回模型校验详情。 |
| `PROJECT_VALIDATION_FAILED` | 数据错误 | 工程存在阻断项，不能发布。 | 按校验结果修复模型。 |
| `ASSET_REFERENCE_INVALID` | 数据错误 | 引用的资产不存在、不可访问或版本不兼容。 | 修复资产引用或升级资产版本。 |
| `RESOURCE_REFERENCE_INVALID` | 数据错误 | 工程引用的资源文件不存在或不可访问。 | 修复资源引用或重新导入资源。 |
| `PERMISSION_DENIED` | 权限错误 | 当前用户无权执行该操作。 | 提示用户申请权限。 |
| `PROJECT_STORAGE_UNAVAILABLE` | 依赖错误 | 工程存储不可用。 | 进入只读或阻断写入，通知诊断服务。 |
| `VERSION_COMPATIBILITY_FAILED` | 依赖错误 | 版本兼容校验失败。 | 阻断操作或进入迁移流程。 |
| `SNAPSHOT_GENERATION_FAILED` | 运行错误 | 发布快照生成失败。 | 返回失败原因并记录审计和诊断事件。 |

### 11.8 幂等与并发要求

| 方法 | 幂等要求 | 并发控制 | 说明 |
|---|---|---|---|
| `CreateProject` | 是 | 请求 ID | 重复请求不得创建多个工程。 |
| `ListProjects` | 不适用 | 不适用 | 只读查询。 |
| `GetProject` | 不适用 | 不适用 | 只读查询。 |
| `UpdateProjectModel` | 是 | 工程版本号 + 乐观锁 | 基于旧版本提交的写入必须被阻断。 |
| `ValidateProject` | 是 | 按工程版本校验 | 同一工程版本重复校验结果应一致。 |
| `AddAssetReference` | 是 | 资产引用 ID + 工程版本号 | 重复添加同一引用应返回已有结果。 |
| `RemoveAssetReference` | 是 | 工程版本号 | 需要校验影响范围。 |
| `GenerateProjectSnapshot` | 是 | 工程版本号 + 快照 ID | 同一工程版本和快照策略可重复生成同等快照。 |
| `ImportProject` | 是 | 导入任务 ID | 避免重复导入。 |
| `ExportProject` | 是 | 导出任务 ID | 避免重复生成冗余导出文件。 |
| `ArchiveProject` | 是 | 工程状态机 | 已归档工程重复归档应返回当前状态。 |

### 11.9 契约文件引用

| 契约类型 | 契约文件 | 说明 |
|---|---|---|
| API | `docs/huayan/接口与契约/engineering/project/openapi.yaml` | 工程模型服务同步 API 契约。 |
| Event | `docs/huayan/接口与契约/events/engineering/project-events.yaml` | 工程模型服务事件契约。 |
| Message | `docs/huayan/接口与契约/messages/engineering/project-message-schema.yaml` | 工程模型服务异步消息契约。 |
| Config | `docs/huayan/接口与契约/config/engineering/project-config-schema.yaml` | 工程模型服务配置 Schema。 |

## 12. 数据设计

### 12.1 本服务拥有的数据

| 数据对象 | 数据类型 | 说明 |
|---|---|---|
| `ProjectDocument` | 模型 | 当前工程事实源。 |
| `ProjectModel` | 模型 | 当前工程模型集合。 |
| `ProjectMetadata` | 记录 | 工程摘要和索引信息。 |
| `ProjectRevision` | 记录 | 工程修订版本和变更摘要。 |
| `ProjectValidationRecord` | 记录 | 最近一次或历史模型校验结果摘要。 |
| `ProjectSnapshot` | 文件 / 模型快照 | 发布包服务使用的冻结工程模型视图。 |
| `ProjectImportRecord` | 记录 | 工程导入任务和结果。 |
| `ProjectExportRecord` | 记录 | 工程导出任务和结果。 |

### 12.2 本服务读取的数据

| 数据对象 | 来源服务 | 读取方式 | 用途 |
|---|---|---|---|
| `EngineeringAsset` | `hy-service-engineering-asset` | API | 查询对象模板、页面模板、规则模板等。 |
| `AssetPackage` | `hy-service-engineering-asset` | API | 创建工程、引用资产包、校验资产版本。 |
| `VersionCompatibility` | `hy-service-governance-version` | API | 判断模型、资产、服务、发布版本兼容关系。 |
| `ResourceFileRef` | `hy-service-storage-resource` | API | 校验图片、图标、附件等资源引用是否有效。 |
| `PermissionDecision` | `hy-service-security-permission` | API | 判断用户是否有操作权限。 |

### 12.3 本服务发布的数据

| 数据对象 | 消费方 | 发布方式 | 说明 |
|---|---|---|---|
| `ProjectSnapshot` | `hy-service-engineering-package` | API / File | 发布包生成输入。 |
| `ModelValidationResult` | `hy-designer`、`hy-service-engineering-package` | API / Event | 工程校验结果。 |
| `ProjectCreatedEvent` | `governance-audit`、`governance-version` | Event | 工程创建通知。 |
| `ProjectUpdatedEvent` | `governance-audit`、`governance-version`、`diagnostics-health` | Event | 工程模型变更通知。 |
| `ProjectAssetReferenceChangedEvent` | `governance-version`、`diagnostics-health` | Event | 资产引用变化通知。 |
| `ProjectSnapshotGeneratedEvent` | `engineering-package`、`governance-audit`、`governance-version` | Event | 快照生成完成通知。 |

### 12.4 本服务不得修改的数据

| 数据对象 | 主责服务 | 说明 |
|---|---|---|
| `EngineeringAsset` | `hy-service-engineering-asset` | 本服务只引用资产，不修改资产主数据。 |
| `AssetPackage` | `hy-service-engineering-asset` | 本服务只记录引用关系。 |
| `RuntimeState` | `hy-service-runtime-state` | 工程模型服务不保存实时状态。 |
| `RuntimeAlarmState` | `hy-service-runtime-alarm` | 工程模型服务不保存当前告警状态。 |
| `HistoryData` | `hy-service-storage-history` | 工程模型服务不归档运行历史。 |
| `ResourceFile` | `hy-service-storage-resource` | 本服务不直接管理资源文件底层存储。 |
| `PermissionPolicy` | `hy-service-security-permission` | 本服务只请求授权判断，不修改权限策略。 |
| `AuditRecord` | `hy-service-governance-audit` | 本服务提交审计事件，不管理审计记录。 |

### 12.5 数据生命周期

| 生命周期阶段 | 触发条件 | 处理方式 | 说明 |
|---|---|---|---|
| 创建 | 用户创建空白工程或基于资产包创建工程 | 创建 `ProjectDocument`、`ProjectMetadata`、初始 `ProjectRevision` | 必须审计。 |
| 修改 | 用户保存模型变更 | 校验版本号、写入模型变更、生成新修订版本 | 使用乐观锁。 |
| 校验 | 用户手动校验或发布前校验 | 生成 `ModelValidationResult` | 阻断项会阻止发布。 |
| 快照 | 发布包服务请求发布输入 | 基于指定工程版本生成 `ProjectSnapshot` | 快照不可变。 |
| 导出 | 用户导出工程 | 生成导出任务和导出文件引用 | 底层文件由资源存储服务处理。 |
| 归档 | 用户归档工程 | 更新工程状态为归档 | 归档工程默认只读。 |
| 删除 / 废弃 | 后续按产品策略确定 | 当前建议先采用归档，不直接物理删除 | 物理删除需专项评审。 |

## 13. 数据存储与迁移设计

### 13.1 持久化对象

| 持久化对象 | 存储方式 | 存储归属 | 说明 |
|---|---|---|---|
| `ProjectDocument` | 结构化工程文件 / 数据库存储，具体实现待存储设计确定 | 本服务 | 工程事实源必须可版本化、可备份、可校验。 |
| `ProjectMetadata` | 索引数据 | 本服务 | 用于工程列表、检索、状态过滤。 |
| `ProjectRevision` | 版本记录 | 本服务 | 用于并发控制、变更追溯、快照依据。 |
| `ProjectSnapshot` | 文件 / 对象引用 | 本服务生成，底层可依赖资源存储 | 快照生成后不可变。 |
| `ProjectValidationRecord` | 记录 | 本服务 | 保存最近校验摘要和必要历史校验结果。 |

### 13.2 存储策略

| 策略项 | 说明 |
|---|---|
| 备份策略 | 工程事实源、修订记录、发布快照必须进入备份范围。 |
| 恢复策略 | 支持按工程版本恢复，恢复操作必须审计。 |
| 清理策略 | 临时导入、导出、校验中间文件可按策略清理。 |
| 数据保留策略 | 工程归档后保留周期由产品和交付策略确定。 |
| 索引策略 | 工程列表、工程状态、更新时间、标签、版本应建立索引。 |

### 13.3 迁移策略

| 迁移场景 | 迁移方式 | 兼容要求 | 说明 |
|---|---|---|---|
| 模型 Schema 新增可选字段 | 自动迁移 | 向后兼容 | 旧工程打开时补默认值。 |
| 模型语义变化 | 工具迁移 / 阻断 | 需显式迁移 | 不允许静默解释未知语义。 |
| 资产引用版本升级 | 引导迁移 | 需兼容校验 | 调用版本治理服务判断兼容性。 |
| 存储结构升级 | 工具迁移 | 需备份和回滚 | 迁移前生成备份点。 |

## 14. 数据一致性与事务设计

| 场景 | 一致性要求 | 事务边界 | 失败处理 |
|---|---|---|---|
| 创建工程 | 强一致 | 单服务事务 | 创建失败不得产生半成品工程。 |
| 保存工程模型 | 强一致 | 单服务事务 + 乐观锁 | 版本冲突时阻断保存。 |
| 添加资产引用 | 快照一致 | 本服务写引用，资产服务只读 | 资产版本不兼容时阻断。 |
| 工程校验 | 快照一致 | 按指定工程版本生成校验结果 | 校验期间工程变更不影响当前校验结果。 |
| 发布快照生成 | 快照一致 | 基于指定工程版本冻结 | 快照生成失败不得影响工程当前版本。 |
| 审计记录 | 最终一致 | 工程操作先完成，审计事件异步提交 | 审计失败需记录诊断事件并进入补偿队列。 |
| 诊断事件 | 最终一致 | 异步事件 | 诊断服务不可用时可缓存或降级。 |

## 15. 功能设计

| 功能编号 | 功能名称 | 功能说明 | 输入 | 输出 |
|---|---|---|---|---|
| F-001 | 工程创建 | 创建空白工程或基于资产包创建工程。 | `CreateProjectRequest` | `ProjectSummary` |
| F-002 | 工程读取 | 读取工程摘要、完整工程或指定模型片段。 | `GetProjectRequest` | `ProjectDocument` |
| F-003 | 工程模型保存 | 保存工程模型变更，生成工程修订版本。 | `UpdateProjectModelRequest` | `ProjectUpdateResult` |
| F-004 | 工程模型校验 | 对工程结构、引用、类型、规则、接入映射、版本兼容执行校验。 | `ValidateProjectRequest` | `ModelValidationResult` |
| F-005 | 资产引用管理 | 添加、移除、查询工程资产引用。 | `AssetReferenceRequest` | `AssetReferenceResult` |
| F-006 | 发布快照生成 | 生成发布包服务使用的工程模型快照。 | `GenerateProjectSnapshotRequest` | `ProjectSnapshot` |
| F-007 | 工程导入导出 | 支持工程文件导入导出。 | `ImportProjectRequest` / `ExportProjectRequest` | `ProjectImportResult` / `ProjectExportResult` |
| F-008 | 工程归档 | 将工程置为归档状态。 | `ArchiveProjectRequest` | `ProjectArchiveResult` |

### 15.1 工程创建

工程创建支持两种初始化方式：

1. 空白工程初始化；
2. 基于资产包初始化。

空白工程必须生成最小可编辑的 `ProjectDocument`。基于资产包初始化时，本服务只创建工程实例和资产引用关系，资产包主数据仍归工程资产服务。

### 15.2 工程模型保存

工程模型保存必须基于工程版本号执行乐观并发控制。保存请求应描述模型变更范围，并生成新的工程修订版本。

### 15.3 工程模型校验

工程模型校验至少包括：

- 结构校验；
- 引用校验；
- 类型校验；
- 页面绑定校验；
- 规则表达式校验；
- 动作参数与路由校验；
- 告警条件与恢复条件校验；
- 趋势采样与归档策略校验；
- 接入映射校验；
- 资产版本兼容校验；
- 发布前阻断项校验。

### 15.4 发布快照生成

发布快照必须基于指定工程修订版本生成，不允许基于可变工作区直接发布。快照生成后不可变，并应记录快照 ID、工程版本、资产版本、生成时间和调用方。

## 16. 核心流程设计

### 16.1 创建空白工程流程

```text
hy-designer 发起 CreateProject
→ 权限校验
→ 创建 ProjectMetadata
→ 创建最小 ProjectDocument
→ 创建初始 ProjectRevision
→ 发布 ProjectCreated 事件
→ 记录审计
→ 返回 ProjectSummary
```

| 步骤 | 处理对象 | 处理说明 |
|---|---|---|
| 1 | `CreateProjectRequest` | 校验工程名称、创建人、初始化方式。 |
| 2 | `PermissionDecision` | 调用权限服务校验 `project:create`。 |
| 3 | `ProjectDocument` | 创建空白工程事实源。 |
| 4 | `ProjectRevision` | 创建初始版本。 |
| 5 | `ProjectCreatedEvent` | 发布工程创建事件。 |
| 6 | `AuditAction` | 记录创建审计。 |

### 16.2 工程模型保存流程

```text
hy-designer 提交 UpdateProjectModel
→ 权限校验
→ 工程版本检查
→ 应用模型变更
→ 执行基础结构校验
→ 生成 ProjectRevision
→ 发布 ProjectUpdated 事件
→ 记录审计
→ 返回 ProjectUpdateResult
```

| 步骤 | 处理对象 | 处理说明 |
|---|---|---|
| 1 | `UpdateProjectModelRequest` | 校验工程 ID、基线版本、变更集。 |
| 2 | `PermissionDecision` | 校验 `project:update`。 |
| 3 | `ProjectRevision` | 检查版本冲突。 |
| 4 | `ProjectModel` | 应用对象、点位、页面、规则等变更。 |
| 5 | `ProjectUpdatedEvent` | 发布工程更新事件。 |
| 6 | `AuditAction` | 记录变更范围、操作者、版本变化。 |

### 16.3 工程模型校验流程

```text
ValidateProject 请求
→ 加载指定工程版本
→ 解析资产引用
→ 校验资源引用
→ 校验模型结构和语义
→ 校验版本兼容
→ 生成 ModelValidationResult
→ 发布 ProjectValidated 事件
→ 返回校验结果
```

| 步骤 | 处理对象 | 处理说明 |
|---|---|---|
| 1 | `ProjectDocument` | 加载指定工程版本。 |
| 2 | `AssetPackage` | 查询并解析资产引用。 |
| 3 | `ResourceFileRef` | 校验资源引用是否有效。 |
| 4 | `ProjectModel` | 校验对象、点位、页面、绑定、动作、规则、告警、趋势、接入映射。 |
| 5 | `VersionCompatibility` | 校验模型和资产版本兼容性。 |
| 6 | `ModelValidationResult` | 生成校验结果。 |

### 16.4 发布快照生成流程

```text
hy-service-engineering-package 请求 GenerateProjectSnapshot
→ 校验系统内部调用权限
→ 加载指定工程版本
→ 执行发布级模型校验
→ 冻结工程模型和资产引用版本
→ 生成 ProjectSnapshot
→ 发布 ProjectSnapshotGenerated 事件
→ 返回 ProjectSnapshot
```

| 步骤 | 处理对象 | 处理说明 |
|---|---|---|
| 1 | `GenerateProjectSnapshotRequest` | 校验工程 ID、版本、快照策略。 |
| 2 | `ProjectDocument` | 加载指定工程版本。 |
| 3 | `ModelValidationResult` | 发布级校验必须无阻断项。 |
| 4 | `AssetReference` | 冻结资产引用版本。 |
| 5 | `ProjectSnapshot` | 生成不可变发布快照。 |
| 6 | `ProjectSnapshotGeneratedEvent` | 发布快照生成事件。 |

## 17. 服务依赖设计

### 17.1 上游依赖

| 上游对象 | 类型 | 调用内容 | 说明 |
|---|---|---|---|
| `hy-designer` | 应用 | 工程建模、保存、校验、导入、导出 | 主要用户入口。 |
| `hy-service-engineering-package` | 微服务 | 请求发布快照 | 发布包生成前置依赖。 |
| `hy-service-engineering-deployment` | 微服务 | 查询工程发布相关状态 | 部署编排需要读取工程发布状态。 |
| `hy-service-intelligence-assistant` | 微服务 | 提交模型草稿建议 | 只能提交建议，不能直接写入工程事实。 |

### 17.2 下游依赖

| 下游对象 | 类型 | 依赖内容 | 说明 |
|---|---|---|---|
| `hy-service-engineering-asset` | 微服务 | 资产查询、资产包查询、资产版本解析 | 工程引用资产时必需。 |
| `hy-service-governance-version` | 微服务 | 版本兼容校验 | 发布前和资产引用时必需。 |
| `hy-service-storage-resource` | 微服务 | 资源引用解析和校验 | 页面资源、图标、附件引用需要。 |
| `hy-service-security-permission` | 微服务 | 权限判断 | 写操作和关键操作必需。 |
| `hy-service-governance-audit` | 微服务 | 审计记录 | 关键操作必需。 |
| `hy-service-diagnostics-health` | 微服务 | 健康状态和诊断事件 | 运行观测必需。 |

### 17.3 基础设施依赖

| 基础设施 | 用途 | 是否必需 | 说明 |
|---|---|---:|---|
| 工程存储目录 / 工程数据存储 | 保存工程事实源、修订版本、索引 | 是 | 具体存储形态待数据存储设计确定。 |
| 消息组件 | 发布工程事件 | 否 | 单进程或本地部署可替换为本地事件机制。 |
| 对象存储 | 保存导入导出文件、快照文件 | 否 | 可由 `hy-service-storage-resource` 屏蔽。 |

### 17.4 依赖失败处理

| 依赖对象 | 失败场景 | 处理策略 |
|---|---|---|
| `hy-service-engineering-asset` | 资产服务不可用 | 工程读取可继续；资产引用、资产校验、基于资产包创建工程阻断。 |
| `hy-service-governance-version` | 版本服务不可用 | 保存可按策略降级；发布快照生成必须阻断。 |
| `hy-service-storage-resource` | 资源服务不可用 | 工程读取可继续；资源引用校验、导入导出、快照资源打包阻断。 |
| `hy-service-security-permission` | 权限服务不可用 | 写操作阻断；只读接口可按配置策略处理。 |
| `hy-service-governance-audit` | 审计服务不可用 | 关键操作可进入审计补偿队列；不能丢失审计意图。 |
| `hy-service-diagnostics-health` | 诊断服务不可用 | 本地缓存诊断事件并继续运行。 |

## 18. 配置设计

### 18.1 服务配置项

| 配置项 | 类型 | 默认值 | 是否必需 | 说明 |
|---|---|---|---:|---|
| `project.storage.root` | string | `/userdata/huayan/projects` | 是 | 工程数据根目录。 |
| `project.max.size.mb` | int | `512` | 否 | 单工程建议最大容量。 |
| `project.autosave.enabled` | bool | `true` | 否 | 是否支持自动保存。 |
| `project.revision.max_count` | int | `1000` | 否 | 单工程最大修订记录数，超过后按策略归档。 |
| `project.validation.strict` | bool | `true` | 否 | 发布前是否启用严格校验。 |
| `snapshot.output.root` | string | `/userdata/huayan/snapshots` | 是 | 发布快照输出目录。 |
| `dependency.timeout.ms` | int | `3000` | 否 | 下游依赖默认调用超时。 |
| `audit.compensation.enabled` | bool | `true` | 否 | 审计失败时是否启用补偿队列。 |

### 18.2 配置来源

| 配置来源 | 说明 |
|---|---|
| 服务本地配置 | 服务启动必需配置。 |
| DeploymentProfile | 部署相关配置，例如存储路径、实例名、依赖地址。 |
| 环境变量 | 可覆盖路径、端口、日志级别等部署环境参数。 |
| 启动参数 | 用于指定配置文件位置、诊断模式、维护模式。 |
| 配置文件 | 服务主要配置来源。 |

### 18.3 配置变更策略

| 配置项 | 是否支持热更新 | 变更影响 | 说明 |
|---|---:|---|---|
| `project.storage.root` | 否 | 需重启并执行迁移 | 涉及工程数据路径。 |
| `project.max.size.mb` | 是 | 无影响 | 新请求即时生效。 |
| `project.autosave.enabled` | 是 | 无影响 | 影响自动保存行为。 |
| `project.validation.strict` | 是 | 无影响 | 影响校验阻断策略。 |
| `snapshot.output.root` | 否 | 需重启 | 涉及快照文件输出路径。 |
| `dependency.timeout.ms` | 是 | 无影响 | 调整依赖调用超时。 |

## 19. 权限与安全设计

### 19.1 权限点

| 权限点 | 说明 | 适用方法 |
|---|---|---|
| `project:create` | 创建工程 | `CreateProject` |
| `project:read` | 读取工程 | `ListProjects`、`GetProject` |
| `project:update` | 修改工程模型 | `UpdateProjectModel`、`AddAssetReference`、`RemoveAssetReference` |
| `project:validate` | 校验工程 | `ValidateProject` |
| `project:export` | 导出工程 | `ExportProject` |
| `project:import` | 导入工程 | `ImportProject` |
| `project:archive` | 归档工程 | `ArchiveProject` |
| `project:snapshot` | 生成发布快照 | `GenerateProjectSnapshot`，系统内部权限。 |

### 19.2 安全约束

| 约束编号 | 安全约束 | 说明 |
|---|---|---|
| S-001 | 写操作必须经过权限校验 | 创建、修改、导入、导出、归档、快照生成均需授权。 |
| S-002 | 关键操作必须记录审计 | 工程事实变更必须可追溯。 |
| S-003 | 不得在日志中输出敏感信息 | 用户信息、路径、导入文件内容需脱敏。 |
| S-004 | 不得信任来自外部系统的未校验数据 | 导入工程、智能建议、资产引用必须校验。 |
| S-005 | 导入文件必须执行结构校验和版本校验 | 防止无效或不兼容工程进入系统。 |
| S-006 | 智能辅助结果不得直接写入工程事实 | 必须由用户确认并经过模型校验。 |

## 20. 审计设计

| 审计动作 | 触发条件 | 审计内容 | 说明 |
|---|---|---|---|
| `ProjectCreate` | 创建工程成功或失败 | 操作人、工程 ID、工程名称、初始化方式、结果、失败原因 | 必须审计。 |
| `ProjectUpdate` | 工程模型保存 | 操作人、工程 ID、旧版本、新版本、变更范围、结果 | 必须审计。 |
| `ProjectValidate` | 工程校验 | 操作人、工程 ID、工程版本、校验结果摘要 | 建议审计。 |
| `ProjectAssetReferenceChange` | 资产引用变化 | 操作人、工程 ID、资产 ID、资产版本、变更类型 | 必须审计。 |
| `ProjectSnapshotGenerate` | 生成发布快照 | 调用方、工程 ID、工程版本、快照 ID、结果 | 必须审计。 |
| `ProjectImport` | 导入工程 | 操作人、导入文件引用、结果、迁移情况 | 必须审计。 |
| `ProjectExport` | 导出工程 | 操作人、工程 ID、导出范围、结果 | 必须审计。 |
| `ProjectArchive` | 归档工程 | 操作人、工程 ID、归档原因、结果 | 必须审计。 |

| 操作类型 | 是否审计 | 说明 |
|---|---:|---|
| 创建 | 是 | 工程创建必须审计。 |
| 修改 | 是 | 工程事实变更必须审计。 |
| 删除 | 是 | 当前建议使用归档替代物理删除。 |
| 发布 | 是 | 快照生成和发布输入必须审计。 |
| 部署 | 否 | 部署操作归部署服务审计。 |
| 回滚 | 是 | 工程版本回滚如支持，必须审计。 |
| 导入 | 是 | 导入工程必须审计。 |
| 导出 | 是 | 导出工程必须审计。 |
| 权限变更 | 否 | 权限变更归权限服务审计。 |
| 配置变更 | 是 | 服务配置变更应进入审计或运维记录。 |

## 21. 服务治理设计

| 治理项 | 设计要求 | 说明 |
|---|---|---|
| 服务注册 | 是 | 目标态支持服务发现；单机部署可静态配置。 |
| 服务发现 | 静态配置 / 本地发现 / 注册中心 | 由部署形态决定。 |
| 流量入口 | 直连 / 网关 / 代理 | 工程设计端可通过本地 API 或统一入口访问。 |
| 内部调用 | API / 文件契约 / 事件 | 与资产、版本、资源、权限、审计、诊断服务交互。 |
| 超时策略 | 默认 3000 ms | 依赖调用必须有超时。 |
| 限流策略 | 是 | 对导入、导出、快照生成等重操作限流。 |
| 灰度策略 | 待评审 | 服务升级和模型版本兼容相关。 |
| 降级策略 | 是 | 依赖异常时保留只读能力或阻断关键操作。 |
| 访问控制 | 是 | 写操作和关键读操作必须授权。 |
| 契约治理 | 是 | API、事件、配置必须有版本。 |

## 22. 弹性与故障隔离设计

| 策略 | 是否适用 | 说明 |
|---|---:|---|
| Timeout | 是 | 所有下游调用必须设置超时。 |
| Retry | 是 | 对短暂依赖异常可重试；写操作需保证幂等。 |
| Circuit Breaker | 是 | 资产服务、版本服务、资源服务连续失败时熔断。 |
| Bulkhead | 是 | 导入、导出、快照生成、校验任务应与普通读写隔离。 |
| Rate Limit | 是 | 限制大工程导入导出和频繁校验。 |
| Backpressure | 是 | 校验或快照任务积压时拒绝新任务或排队。 |
| Degrade | 是 | 依赖异常时进入只读或部分能力可用状态。 |
| Compensation | 是 | 审计失败、诊断事件发送失败可进入补偿队列。 |

## 23. 可观测性设计

| 类型 | 设计要求 | 说明 |
|---|---|---|
| Logs | 结构化日志、操作 ID、工程 ID、版本号、错误码 | 敏感字段脱敏。 |
| Metrics | 请求量、错误率、延迟、工程数量、校验耗时、快照耗时、任务队列长度 | 用于运维和容量评估。 |
| Traces | `traceId`、`spanId`、跨服务调用链 | 覆盖权限、资产、版本、资源、审计依赖。 |
| Health | liveness、readiness、dependency health | 支持服务实例健康检查。 |
| Diagnostics | 模型异常、资产引用异常、资源引用异常、版本不兼容 | 上报诊断服务。 |
| Alerts | 存储不可用、校验失败率高、快照失败、依赖熔断 | 触发运维告警。 |
| Correlation | `requestId`、`operationId`、`projectId`、`projectRevision` | 用于定位跨服务问题。 |

## 24. 健康检查与诊断设计

### 24.1 健康检查项

| 检查项 | 健康标准 | 异常影响 |
|---|---|---|
| 进程存活 | 服务进程运行 | 不存活则不可服务。 |
| 工程存储可读 | 可读取工程目录或工程索引 | 不可读时阻断所有工程读取。 |
| 工程存储可写 | 可写入工程数据 | 不可写时进入只读或失败状态。 |
| 工程索引有效 | 工程索引可加载、无损坏 | 损坏时进入维护或失败状态。 |
| 资产服务可用 | 可查询资产版本 | 不可用时阻断资产引用和发布校验。 |
| 版本服务可用 | 可查询版本兼容关系 | 不可用时阻断发布快照。 |
| 资源服务可用 | 可校验资源引用 | 不可用时阻断导入导出和发布资源校验。 |
| 审计服务可用 | 可提交审计事件或进入补偿 | 完全不可用时阻断高风险操作或进入补偿。 |

### 24.2 诊断指标

| 指标 | 说明 | 单位 |
|---|---|---|
| `project.count` | 工程数量 | count |
| `project.open.latency` | 工程读取耗时 | ms |
| `project.update.latency` | 工程保存耗时 | ms |
| `project.validation.latency` | 工程校验耗时 | ms |
| `project.snapshot.latency` | 快照生成耗时 | ms |
| `project.validation.error_count` | 校验错误数量 | count |
| `project.validation.blocker_count` | 校验阻断项数量 | count |
| `project.storage.error_count` | 工程存储错误数量 | count |
| `project.audit.compensation_queue_size` | 审计补偿队列长度 | count |

### 24.3 诊断事件

| 诊断事件 | 触发条件 | 等级 | 说明 |
|---|---|---|---|
| `ProjectStorageUnavailable` | 工程存储不可读或不可写 | critical | 阻断工程读写。 |
| `ProjectIndexCorrupted` | 工程索引损坏 | error | 需要重建索引或恢复。 |
| `ProjectValidationFailed` | 工程校验存在阻断项 | warning / error | 根据阻断项数量和类型确定等级。 |
| `AssetReferenceBroken` | 工程引用的资产不存在或不兼容 | error | 阻断发布。 |
| `ResourceReferenceBroken` | 工程引用资源不存在 | error | 阻断发布或导出。 |
| `ProjectSnapshotFailed` | 快照生成失败 | error | 发布包生成不可继续。 |
| `DependencyDegraded` | 下游依赖异常 | warning | 服务进入降级状态。 |

## 25. 部署与运行环境设计

| 项目 | 内容 |
|---|---|
| 进程名称 | `hy-service-engineering-project` |
| 监听端口 | 待接口与部署设计确定 |
| 工作目录 | `/userdata/huayan/services/hy-service-engineering-project` |
| 数据目录 | `/userdata/huayan/projects` |
| 日志目录 | `/userdata/huayan/logs/hy-service-engineering-project` |
| 运行用户 | 最小权限服务用户，待部署设计确定 |
| 资源限制 | CPU、内存、文件句柄、线程数待性能评审确定 |
| 启动参数 | `--config <path>`、`--profile <profile>`、`--maintenance` |
| 环境变量 | `HUAYAN_CONFIG_DIR`、`HUAYAN_DATA_DIR`、`HUAYAN_LOG_DIR` |
| 停止策略 | 优雅停止，等待写入和快照任务完成，超时后安全退出 |
| 重启策略 | 异常退出后可自动重启；存储损坏类错误需人工处理 |
| 多实例策略 | 目标态可评估多实例，但同一工程写入必须有租约或锁机制 |

## 26. 服务实例与多实例策略

| 项目 | 说明 |
|---|---|
| 是否有状态 | 有状态服务，拥有工程事实源和工程索引。 |
| 是否允许多实例 | 目标态可评估；默认单实例或按工程分片。 |
| 实例唯一性 | 同一工程同一时间只能有一个写主控实例。 |
| 状态恢复 | 重启后从工程存储和索引恢复。 |
| 主从关系 | 待部署架构评审。 |
| 分片策略 | 可按工程 ID 分片，后续评审。 |
| 负载均衡 | 只读请求可评估负载均衡；写请求需路由到主控实例。 |
| 并发写入 | 使用工程版本号、乐观锁、租约或分布式锁控制。 |

## 27. 异常处理与可靠性设计

### 27.1 异常场景

| 异常场景 | 处理策略 | 是否告警 | 是否审计 |
|---|---|---:|---:|
| 工程不存在 | 返回 `PROJECT_NOT_FOUND` | 否 | 否 |
| 工程版本冲突 | 返回 `PROJECT_VERSION_CONFLICT` | 否 | 是 |
| 工程模型非法 | 返回 `PROJECT_MODEL_INVALID` 和校验详情 | 否 | 是 |
| 工程存储不可写 | 进入只读或失败状态 | 是 | 是 |
| 资产引用无效 | 阻断保存或发布 | 是 | 是 |
| 资源引用无效 | 阻断发布或导出 | 是 | 是 |
| 审计服务不可用 | 写入补偿队列或阻断高风险操作 | 是 | 本地记录 |
| 快照生成失败 | 返回失败原因，保留工程原状态 | 是 | 是 |

### 27.2 重试策略

| 场景 | 是否重试 | 重试次数 | 退避策略 |
|---|---:|---:|---|
| 查询资产服务短暂失败 | 是 | 3 | 指数退避 |
| 查询版本服务短暂失败 | 是 | 3 | 指数退避 |
| 写工程存储失败 | 否 | 0 | 返回错误，避免重复写入造成不一致 |
| 提交审计事件失败 | 是 | 3 + 补偿队列 | 指数退避 |
| 发布诊断事件失败 | 是 | 3 + 本地缓存 | 固定或指数 |

### 27.3 幂等要求

| 操作 | 是否要求幂等 | 幂等键 |
|---|---:|---|
| 创建工程 | 是 | `requestId` |
| 保存工程模型 | 是 | `projectId + baseRevision + changeSetId` |
| 校验工程 | 是 | `projectId + revision + validationProfile` |
| 生成快照 | 是 | `projectId + revision + snapshotProfile` |
| 导入工程 | 是 | `importTaskId` |
| 导出工程 | 是 | `exportTaskId` |
| 归档工程 | 是 | `projectId + targetState` |

## 28. 性能与容量要求

| 指标 | 目标值 | 说明 |
|---|---:|---|
| 单次工程摘要查询延迟 | 待性能评审确定 | 与工程数量和索引有关。 |
| 单次工程读取延迟 | 待性能评审确定 | 与工程大小有关。 |
| 工程保存延迟 | 待性能评审确定 | 与变更集大小和校验策略有关。 |
| 工程校验耗时 | 待性能评审确定 | 与模型规模、规则数量、资源引用数量有关。 |
| 快照生成耗时 | 待性能评审确定 | 与工程规模和资产引用数量有关。 |
| 并发请求数 | 待性能评审确定 | 读写分离策略待评审。 |
| 单工程对象数量 | 待产品和性能评审确定 | 需要后续压测。 |
| 单工程点位数量 | 待产品和性能评审确定 | 需要后续压测。 |
| 启动时间 | 待性能评审确定 | 与工程索引加载有关。 |
| 内存占用 | 待性能评审确定 | 与缓存策略有关。 |

## 29. 版本与兼容设计

### 29.1 版本对象

| 版本对象 | 说明 |
|---|---|
| 服务版本 | `hy-service-engineering-project` 自身版本。 |
| API 契约版本 | 工程模型服务同步接口版本。 |
| 事件契约版本 | 工程模型服务事件版本。 |
| 数据模型版本 | `ProjectDocument`、`ProjectModel`、`ProjectSnapshot` 等模型版本。 |
| 配置版本 | 服务配置 Schema 版本。 |
| 资产引用版本 | 工程引用资产或资产包的版本。 |
| 发布快照版本 | `ProjectSnapshot` 的生成版本。 |

### 29.2 兼容要求

| 兼容对象 | 是否要求兼容 | 不兼容处理 |
|---|---:|---|
| 旧模型 | 是 | 自动迁移 / 警告 / 阻断，按变更级别处理。 |
| 旧发布包 | 是 | 发布包解释由发布包和运行服务处理，本服务需能追溯生成来源。 |
| 旧资产包 | 是 | 调用版本治理服务判断兼容性，不兼容时阻断引用或发布。 |
| 旧接口 | 是 | 保留兼容窗口；不兼容变更需提升主版本。 |
| 旧配置 | 是 | 可迁移配置自动迁移，不可迁移配置阻断启动。 |

## 30. 测试要求

| 测试类型 | 测试内容 |
|---|---|
| 单元测试 | 工程创建、保存、版本冲突、模型校验、资产引用、快照生成。 |
| 契约测试 | API 请求响应、事件数据对象、错误码、权限点。 |
| 集成测试 | 与资产服务、版本服务、资源服务、权限服务、审计服务、诊断服务联调。 |
| 异常测试 | 存储不可用、资产服务不可用、版本服务不可用、审计失败、版本冲突。 |
| 性能测试 | 大工程读取、保存、校验、快照生成。 |
| 兼容测试 | 旧工程模型、旧资产引用、旧配置、旧接口。 |
| 安全测试 | 越权访问、导入非法工程、敏感日志检查、审计缺失检查。 |

## 31. 运行手册

| 运维场景 | 处理方式 | 说明 |
|---|---|---|
| 服务启动失败 | 检查配置文件、工程存储目录、权限、依赖服务地址 | 常见于配置错误或目录权限不足。 |
| 工程存储不可用 | 切换只读、检查磁盘、恢复备份 | 不允许继续写入。 |
| 工程索引损坏 | 进入维护模式，执行索引重建工具 | 重建前保留原始工程数据。 |
| 资产服务不可用 | 禁止资产引用和发布快照，保留工程读取 | 服务进入降级状态。 |
| 版本服务不可用 | 禁止发布快照，保留普通读取和可配置的保存能力 | 防止生成不兼容发布输入。 |
| 审计服务不可用 | 启用审计补偿队列或阻断高风险操作 | 不能静默丢失审计。 |
| 校验耗时过长 | 检查工程规模、规则数量、资源引用、校验配置 | 可调整校验队列和并发策略。 |
| 快照生成失败 | 检查模型阻断项、资产引用、资源引用、输出目录 | 发布包服务不可继续。 |
| 版本不兼容 | 执行模型迁移或升级资产版本 | 不允许静默解释未知模型语义。 |

## 32. 设计约束

本服务必须遵守以下约束：

1. 不得依赖 Qt；
2. 不得绑定具体行业、具体场景、具体业务对象或具体业务流程；
3. 不得越权修改其它服务拥有的数据；
4. 不得绕过权限服务；
5. 不得绕过审计服务；
6. 不得直接连接外部设备或协议；
7. 不得保存运行态实时值；
8. 不得管理资产包主数据；
9. 不得把工程资源文件存储实现写入工程模型语义；
10. 不得静默解释未知模型语义；
11. 不得在核心链路中引入未经评审的动态脚本执行能力。

## 33. 待评审问题

| 编号 | 问题 | 影响范围 | 当前建议 |
|---|---|---|---|
| Q-001 | `ProjectDocument` 采用单文件、数据库结构化存储还是混合存储？ | 存储、性能、迁移、导入导出 | 当前建议采用工程事实源抽象，具体存储形态后续由数据存储设计确定。 |
| Q-002 | 模型校验能力是否完全内置在本服务，还是拆出独立校验工具或校验服务？ | 模型校验、发布、性能 | 当前建议本服务主责校验编排，复杂校验规则可沉淀为可复用校验组件或工具。 |
| Q-003 | 工程多人协同编辑是否纳入目标态？ | 并发控制、版本管理、冲突合并 | 当前文档只定义乐观锁和版本冲突，不展开实时协同。 |
| Q-004 | 工程物理删除是否支持？ | 审计、恢复、数据治理 | 当前建议优先使用归档，物理删除需专项评审。 |
| Q-005 | 工程快照是否由本服务持久化，还是由发布包服务接管？ | 发布链路、存储归属 | 当前建议本服务生成快照，发布包服务消费快照并生成运行发布包。 |
| Q-006 | 智能辅助生成的模型草稿如何进入工程事实源？ | 安全、校验、用户确认 | 当前建议必须由工程设计端用户确认并经过本服务校验后写入。 |

## 34. 修订记录

| 版本 | 日期 | 修改内容 | 修改人 |
|---|---|---|---|
| v0.1 | 2026-07-01 | 服务设计样例初稿 | Project Owner |
