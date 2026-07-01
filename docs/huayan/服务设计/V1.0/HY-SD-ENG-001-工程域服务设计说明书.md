# 工程域服务设计说明书

> 文档编码：HY-SD-ENG-001  
> 文档名称：工程域服务设计说明书  
> 版本号：V1.0  
> 修订内容：初次编写  
> 状态：正式发布  
> 适用范围：Huayan engineering 域后台微服务  
> 更新日期：2026-07-01

## 1. 文档目的

本文档定义 Huayan 工程域后台微服务的服务定位、职责边界、交互接口、数据对象、权限审计、诊断部署和测试要求。

## 2. 架构原则

工程域服务只负责工程设计、资产复用、发布包生成和部署编排，不承担运行状态、协议接入、历史归档和界面渲染。

## 3. 服务清单

| 服务编码 | 服务名称 | 中文名 |
|---|---|---|
| HY-SD-ENG-PROJECT-001 | `hy-service-engineering-project` | 工程模型服务 |
| HY-SD-ENG-ASSET-002 | `hy-service-engineering-asset` | 工程资产服务 |
| HY-SD-ENG-PACKAGE-003 | `hy-service-engineering-package` | 运行发布包服务 |
| HY-SD-ENG-DEPLOYMENT-004 | `hy-service-engineering-deployment` | 部署编排服务 |

## 4. HY-SD-ENG-PROJECT-001 工程模型服务

### 4.1 服务定位

`hy-service-engineering-project` 是工程事实源主责服务，负责 ProjectDocument、ProjectModel、工程修订、模型校验和发布快照生成。本服务不管理工程资产主数据，不执行运行逻辑，不连接现场协议，不保存实时状态。

### 4.2 职责边界

| 类型 | 内容 |
|---|---|
| 主责 | 工程创建、工程读取、模型保存、模型校验、资产引用记录、工程修订、发布快照生成、工程归档 |
| 非主责 | 资产包主数据、运行包生成、部署执行、实时状态、历史归档、外部协议接入 |

### 4.3 交互接口

| 方法 | 调用方 | 请求数据 | 响应数据 | 权限点 | 审计 |
|---|---|---|---|---|---|
| `CreateProject` | `hy-designer` | `CreateProjectRequest` | `ProjectSummary` | `project:create` | 是 |
| `ListProjects` | `hy-designer` | `ListProjectsRequest` | `ProjectList` | `project:read` | 否 |
| `GetProject` | `hy-designer` | `GetProjectRequest` | `ProjectDocument` | `project:read` | 否 |
| `UpdateProjectModel` | `hy-designer` | `UpdateProjectModelRequest` | `ProjectUpdateResult` | `project:update` | 是 |
| `ValidateProject` | `hy-designer`、`hy-service-engineering-package` | `ValidateProjectRequest` | `ModelValidationResult` | `project:validate` | 是 |
| `AddAssetReference` | `hy-designer` | `AddAssetReferenceRequest` | `AssetReferenceResult` | `project:update` | 是 |
| `RemoveAssetReference` | `hy-designer` | `RemoveAssetReferenceRequest` | `AssetReferenceResult` | `project:update` | 是 |
| `GenerateProjectSnapshot` | `hy-service-engineering-package` | `GenerateProjectSnapshotRequest` | `ProjectSnapshot` | `project:snapshot` | 是 |
| `ArchiveProject` | `hy-designer` | `ArchiveProjectRequest` | `ProjectArchiveResult` | `project:archive` | 是 |

### 4.4 数据对象

| 数据对象 | 字段 |
|---|---|
| `ProjectDocument` | `schemaVersion`、`projectId`、`metadata`、`model`、`assetReferences`、`deploymentProfileRef`、`revisions`、`validation` |
| `ProjectModel` | `objects`、`tags`、`pages`、`bindings`、`actions`、`rules`、`events`、`trends`、`adapterMappings` |
| `ProjectRevision` | `revision`、`createdBy`、`createdAt`、`changeSummary` |
| `ProjectSnapshot` | `snapshotId`、`projectId`、`revision`、`model`、`assetReferences`、`createdAt` |
| `ModelValidationResult` | `projectId`、`revision`、`blockers`、`errors`、`warnings`、`summary` |

### 4.5 事件

`ProjectCreated`、`ProjectUpdated`、`ProjectValidated`、`ProjectSnapshotGenerated`、`ProjectArchived`。

### 4.6 部署与测试

进程名为 `hy-service-engineering-project`，数据目录为 `/userdata/huayan/projects`。测试覆盖工程创建、读取、保存、版本冲突、校验、快照和归档。

## 5. HY-SD-ENG-ASSET-002 工程资产服务

### 5.1 服务定位

`hy-service-engineering-asset` 是工程资产和资产包主责服务，负责可复用资产、资产版本、资产包 Manifest、资产依赖和资产包导入导出。本服务不保存当前工程事实源。

### 5.2 职责边界

| 类型 | 内容 |
|---|---|
| 主责 | 资产创建、资产查询、资产版本管理、资产包管理、资产引用解析、资产包导入导出 |
| 非主责 | ProjectDocument、RuntimePackage、运行状态、底层资源文件存储 |

### 5.3 交互接口

| 方法 | 调用方 | 请求数据 | 响应数据 | 权限点 | 审计 |
|---|---|---|---|---|---|
| `CreateAsset` | `hy-designer` | `CreateAssetRequest` | `AssetSummary` | `asset:create` | 是 |
| `GetAsset` | project/package | `GetAssetRequest` | `EngineeringAsset` | `asset:read` | 否 |
| `ListAssets` | `hy-designer` | `ListAssetsRequest` | `AssetList` | `asset:read` | 否 |
| `CreateAssetPackage` | `hy-designer` | `CreateAssetPackageRequest` | `AssetPackageSummary` | `asset-package:create` | 是 |
| `ResolveAssetReference` | project/package | `ResolveAssetReferenceRequest` | `ResolvedAssetReference` | `asset:resolve` | 否 |
| `ImportAssetPackage` | `hy-designer` | `ImportAssetPackageRequest` | `AssetPackageImportResult` | `asset-package:import` | 是 |
| `ExportAssetPackage` | `hy-designer` | `ExportAssetPackageRequest` | `AssetPackageExportResult` | `asset-package:export` | 是 |
| `DeprecateAsset` | `hy-designer` | `DeprecateAssetRequest` | `AssetLifecycleResult` | `asset:deprecate` | 是 |

### 5.4 数据对象

| 数据对象 | 字段 |
|---|---|
| `EngineeringAsset` | `assetId`、`assetType`、`assetName`、`assetVersion`、`content`、`resourceRefs`、`compatibility` |
| `AssetPackage` | `packageId`、`packageName`、`packageVersion`、`manifest`、`assets`、`resourceRefs` |
| `AssetManifest` | `schemaVersion`、`packageVersion`、`dependencies`、`resources`、`compatibility` |
| `ResolvedAssetReference` | `assetRefId`、`assetId`、`assetVersion`、`resolvedContent`、`compatibilityResult` |

### 5.5 事件

`AssetCreated`、`AssetUpdated`、`AssetPackagePublished`、`AssetPackageImported`、`AssetDeprecated`。

### 5.6 部署与测试

进程名为 `hy-service-engineering-asset`，数据目录为 `/userdata/huayan/assets`。测试覆盖资产创建、资产包导入导出、引用解析、版本兼容和资源缺失处理。

## 6. HY-SD-ENG-PACKAGE-003 运行发布包服务

### 6.1 服务定位

`hy-service-engineering-package` 负责将 ProjectSnapshot、资产引用、资源引用、版本信息和部署上下文组装为 RuntimePackage。本服务不直接读取可变工程工作区，不执行部署，不解释运行模型。

### 6.2 职责边界

| 类型 | 内容 |
|---|---|
| 主责 | 发布包构建、Manifest 生成、发布包校验、发布包查询、发布包导出、发布包废弃 |
| 非主责 | 工程模型编辑、资产主数据、部署执行、运行解释、实时状态 |

### 6.3 交互接口

| 方法 | 调用方 | 请求数据 | 响应数据 | 权限点 | 审计 |
|---|---|---|---|---|---|
| `BuildRuntimePackage` | `hy-designer` | `BuildRuntimePackageRequest` | `RuntimePackageSummary` | `package:build` | 是 |
| `ValidateRuntimePackage` | designer/deployment | `ValidateRuntimePackageRequest` | `PackageValidationResult` | `package:validate` | 是 |
| `GetRuntimePackage` | designer/deployment/runtime | `GetRuntimePackageRequest` | `RuntimePackageManifest` | `package:read` | 否 |
| `ExportRuntimePackage` | `hy-designer` | `ExportRuntimePackageRequest` | `PackageExportResult` | `package:export` | 是 |
| `DeprecateRuntimePackage` | `hy-designer` | `DeprecateRuntimePackageRequest` | `PackageLifecycleResult` | `package:deprecate` | 是 |

### 6.4 数据对象

| 数据对象 | 字段 |
|---|---|
| `RuntimePackage` | `packageId`、`packageVersion`、`manifest`、`modelSnapshot`、`resourceBundleRef` |
| `RuntimePackageManifest` | `schemaVersion`、`projectId`、`projectRevision`、`assetVersions`、`resourceRefs`、`createdAt` |
| `PackageBuildRecord` | `buildId`、`packageId`、`status`、`startedAt`、`finishedAt`、`errorCode` |
| `PackageValidationResult` | `packageId`、`blockers`、`errors`、`warnings`、`summary` |

### 6.5 事件

`RuntimePackageBuilt`、`RuntimePackageValidated`、`RuntimePackageExported`、`RuntimePackageDeprecated`。

### 6.6 部署与测试

进程名为 `hy-service-engineering-package`，数据目录为 `/userdata/huayan/packages`。测试覆盖构建、校验失败、资源缺失、版本不兼容、幂等构建和导出。

## 7. HY-SD-ENG-DEPLOYMENT-004 部署编排服务

### 7.1 服务定位

`hy-service-engineering-deployment` 负责部署配置、部署计划、部署执行、升级、回滚和服务实例状态协同。本服务不生成 RuntimePackage，不解释运行模型，不连接外部协议。

### 7.2 职责边界

| 类型 | 内容 |
|---|---|
| 主责 | 部署计划、部署执行、部署状态、回滚、服务实例查询、部署记录 |
| 非主责 | 发布包构建、运行模型解释、协议接入、实时状态计算 |

### 7.3 交互接口

| 方法 | 调用方 | 请求数据 | 响应数据 | 权限点 | 审计 |
|---|---|---|---|---|---|
| `CreateDeploymentPlan` | designer/ops | `CreateDeploymentPlanRequest` | `DeploymentPlan` | `deployment:plan` | 是 |
| `ExecuteDeployment` | designer/ops | `ExecuteDeploymentRequest` | `DeploymentRecord` | `deployment:execute` | 是 |
| `RollbackDeployment` | designer/ops | `RollbackDeploymentRequest` | `RollbackRecord` | `deployment:rollback` | 是 |
| `GetDeploymentStatus` | designer/ops | `GetDeploymentStatusRequest` | `DeploymentStatus` | `deployment:read` | 否 |
| `ListServiceInstances` | designer/ops | `ListServiceInstancesRequest` | `ServiceInstanceList` | `deployment:read` | 否 |

### 7.4 数据对象

| 数据对象 | 字段 |
|---|---|
| `DeploymentProfile` | `profileId`、`nodes`、`serviceInstances`、`directories`、`ports`、`resourceLimits` |
| `DeploymentPlan` | `planId`、`packageId`、`targetNodes`、`steps`、`rollbackPlanRef` |
| `DeploymentRecord` | `deploymentId`、`planId`、`status`、`startedAt`、`finishedAt`、`result` |
| `ServiceInstance` | `instanceId`、`serviceName`、`nodeId`、`status`、`version`、`health` |

### 7.5 事件

`DeploymentPlanned`、`DeploymentStarted`、`DeploymentSucceeded`、`DeploymentFailed`、`DeploymentRolledBack`。

### 7.6 部署与测试

进程名为 `hy-service-engineering-deployment`，数据目录为 `/userdata/huayan/deployment`。测试覆盖计划生成、执行成功、执行失败、回滚、版本不兼容和实例状态查询。

## 8. V1.0 不支持范围

1. 多用户实时协同编辑不进入 V1.0；
2. 跨节点自动弹性扩缩容不进入 V1.0；
3. 发布包签名校验采用预留字段，签名算法不在 V1.0 中实现；
4. 物理删除工程不进入 V1.0，工程生命周期以归档为终态。

## 9. 修订记录

| 版本号 | 修订内容 | 日期 |
|---|---|---|
| V1.0 | 初次编写 | 2026-07-01 |
