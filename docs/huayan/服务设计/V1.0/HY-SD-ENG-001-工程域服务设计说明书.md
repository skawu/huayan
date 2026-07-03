---
Status: canonical
Language: CN
Maintainer: Huayan Project Team
Last updated: 2026-07-02
---

# 工程域服务设计说明书

> 文档编码：HY-SD-ENG-001  
> 文档名称：工程域服务设计说明书  
> 版本号：V1.0  
> 修订内容：补充运行发布包服务开发输入  
> 状态：正式发布  
> 适用范围：Huayan engineering 域后台微服务  
> 更新日期：2026-07-02

## 1. 文档目的

本文档定义 Huayan 工程域后台微服务的服务定位、职责边界、交互接口、数据对象、权限审计、诊断部署和测试要求。

## 2. 架构原则

工程域服务只负责工程设计、资产复用、发布包生成和部署编排，不承担运行状态、协议接入、历史归档和界面渲染。

工程域服务之间通过稳定的应用接口和数据契约协同，不访问其它服务的私有存储目录。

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
| `GetSnapshot` | `hy-service-engineering-package` | `GetSnapshotRequest` | `ProjectSnapshot` | `project:snapshot:read` | 否 |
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
| `CreateAsset` | `hy-designer` | `CreateAssetRequest` | `EngineeringAsset` | `asset:create` | 是 |
| `UpdateAsset` | `hy-designer` | `UpdateAssetRequest` | `EngineeringAsset` | `asset:update` | 是 |
| `GetAsset` | project/package | `GetAssetRequest` | `EngineeringAsset` | `asset:read` | 否 |
| `ListAssets` | `hy-designer` | `ListAssetsRequest` | `AssetList` | `asset:read` | 否 |
| `ReleaseAsset` | `hy-designer` | `ReleaseAssetRequest` | `EngineeringAsset` | `asset:release` | 是 |
| `DeprecateAsset` | `hy-designer` | `DeprecateAssetRequest` | `EngineeringAsset` | `asset:deprecate` | 是 |
| `CreateAssetPackage` | `hy-designer` | `CreateAssetPackageRequest` | `AssetPackage` | `asset-package:create` | 是 |
| `GetAssetPackage` | package/deployment | `GetAssetPackageRequest` | `AssetPackage` | `asset-package:read` | 否 |
| `ListAssetPackages` | `hy-designer` | `ListAssetPackagesRequest` | `AssetPackageList` | `asset-package:read` | 否 |
| `ValidateAssetPackage` | package/deployment | `ValidateAssetPackageRequest` | `AssetPackageValidationResult` | `asset-package:validate` | 否 |
| `InstantiateAssetPackage` | project/package | `InstantiateAssetPackageRequest` | `AssetInstantiationResult` | `asset-package:instantiate` | 是 |
| `ImportAssetPackage` | `hy-designer` | `ImportAssetPackageRequest` | `AssetPackageImportResult` | `asset-package:import` | 是 |
| `ExportAssetPackage` | `hy-designer` | `ExportAssetPackageRequest` | `AssetPackageExportResult` | `asset-package:export` | 是 |

### 5.4 数据对象

| 数据对象 | 字段 |
|---|---|
| `EngineeringAsset` | `assetId`、`assetName`、`assetType`、`assetVersion`、`status`、`modelPayload`、`resourceRefs`、`dependencies`、`compatibility`、`metadata` |
| `AssetPackage` | `packageId`、`packageName`、`packageType`、`packageVersion`、`status`、`manifest`、`assetRefs`、`resourceRefs`、`entryPoints`、`compatibility`、`metadata` |
| `AssetManifest` | `manifestVersion`、`packageId`、`packageType`、`assets`、`dependencies`、`resources`、`contentHash`、`createdAt` |
| `AssetInstantiationResult` | `packageId`、`packageVersion`、`targetProjectId`、`assetReferenceJson`、`modelFragmentsJson`、`resourceRefs`、`warnings` |

### 5.5 事件

`AssetCreated`、`AssetUpdated`、`AssetReleased`、`AssetPackagePublished`、`AssetPackageImported`、`AssetDeprecated`。

### 5.6 部署与测试

进程名为 `hy-service-engineering-asset`，数据目录为 `/userdata/huayan/assets`。测试覆盖资产创建、资产包导入导出、引用解析、版本兼容和资源缺失处理。

## 6. HY-SD-ENG-PACKAGE-003 运行发布包服务

### 6.1 服务定位

`hy-service-engineering-package` 是运行发布包主责服务，负责将已经校验的 `ProjectSnapshot`、工程资产引用、资源清单、版本信息和部署目标上下文组装为可被运行域服务加载的 `RuntimePackage`。

本服务只处理发布态产物，不修改 `ProjectDocument`，不维护工程资产主数据，不执行部署，不解释运行模型，不写入运行状态。

### 6.2 设计目标

| 目标 | 内容 |
|---|---|
| 稳定输入 | 只接受 `ProjectSnapshot`、资产引用和部署目标上下文，不直接读取可变工程工作区。 |
| 可复现构建 | 相同 snapshot、资产版本和构建参数应产生稳定的内容校验值。 |
| 边界清晰 | 工程模型、资产主数据、资源文件和部署执行分别由对应主责服务管理。 |
| 可诊断 | 构建失败必须返回稳定错误码、失败位置和依赖对象。 |
| 可恢复 | 构建记录、发布包 Manifest 和导出结果应可重启恢复。 |

### 6.3 职责边界

| 类型 | 内容 |
|---|---|
| 主责 | 发布包构建、发布包 Manifest 生成、发布包校验、发布包查询、发布包导出、发布包归档、构建记录保存 |
| 非主责 | 工程模型编辑、工程事实源保存、资产主数据维护、资源文件二进制存储、部署执行、运行解释、实时状态、历史数据 |
| 上游调用方 | `hy-designer`、`hy-service-engineering-deployment` |
| 下游依赖 | `hy-service-engineering-project`、`hy-service-engineering-asset`、`hy-service-storage-resource`、`hy-service-governance-version`、`hy-service-governance-audit` |

### 6.4 构建输入来源

| 输入 | 来源服务 | 获取方式 | 说明 |
|---|---|---|---|
| 工程校验结果 | `hy-service-engineering-project` | `ValidateProject(projectId)` | 存在 blocker 或 error 时不得构建。 |
| 工程快照 | `hy-service-engineering-project` | `GenerateProjectSnapshot(projectId)` 或 `GetSnapshot(snapshotId)` | 构建必须基于固定快照。 |
| 工程模型 | `ProjectSnapshot` | `ProjectSnapshot.model` | 作为 `ModelBundle` 的核心模型输入。 |
| 资产引用 | `ProjectSnapshot` | `ProjectSnapshot.assetReferences` | 用于锁定资产 ID、资产版本和资产包 ID。 |
| 单资产内容 | `hy-service-engineering-asset` | `GetAsset(assetId)` | 校验资产存在、版本一致、状态可用。 |
| 资产包内容 | `hy-service-engineering-asset` | `GetAssetPackage(packageId)`、`ValidateAssetPackage(packageId)` | 校验包存在、版本一致、包内引用完整。 |
| 资源引用 | `hy-service-engineering-asset` / `ProjectSnapshot` | `resourceRefs` | 二进制资源内容由资源服务管理。 |
| 资源元数据 | `hy-service-storage-resource` | `ValidateResourceRefs(resourceRefs)` | 缺失资源不得构建。 |
| 版本兼容信息 | `hy-service-governance-version` | `CheckCompatibility` | 校验模型、资产、运行包和目标运行域兼容性。 |

### 6.5 构建流程

1. 接收 `BuildRuntimePackageRequest`，校验 `projectId`、`snapshotId`、`targetProfileId`、`requestedBy` 和 `idempotencyKey`；
2. 调用工程模型服务进行工程校验，存在阻断项时返回 `PACKAGE_PROJECT_VALIDATION_FAILED`；
3. 获取或生成 `ProjectSnapshot`，并锁定 `snapshotId`、`projectRevision`、`assetReferences`；
4. 根据资产引用读取 `EngineeringAsset` 和 `AssetPackage`，校验资产版本、包版本、包状态和资源引用；
5. 生成 `ModelBundle`，包括工程模型、资产模型片段、绑定索引、接入映射索引、规则索引和页面引用索引；
6. 生成 `ResourceManifest`，只记录资源引用、大小、内容校验值和用途，不复制资源主数据；
7. 生成 `RuntimePackageManifest`，写入工程、快照、资产、资源、兼容性、构建者和构建时间；
8. 计算 `contentHash`，写入发布包目录；
9. 记录 `PackageBuildRecord`；
10. 发布 `RuntimePackageBuilt` 或 `RuntimePackageBuildFailed` 事件。

### 6.6 接口契约

| 方法 | 调用方 | 请求数据 | 响应数据 | 权限点 | 审计 |
|---|---|---|---|---|---|
| `BuildRuntimePackage` | `hy-designer`、`hy-service-engineering-deployment` | `BuildRuntimePackageRequest` | `PackageBuildResult` | `package:build` | 是 |
| `GetRuntimePackage` | designer/deployment/runtime | `GetRuntimePackageRequest` | `RuntimePackage` | `package:read` | 否 |
| `ListRuntimePackages` | `hy-designer`、deployment | `ListRuntimePackagesRequest` | `RuntimePackageList` | `package:read` | 否 |
| `ValidateRuntimePackage` | designer/deployment | `ValidateRuntimePackageRequest` | `PackageValidationResult` | `package:validate` | 是 |
| `ExportRuntimePackage` | `hy-designer`、deployment | `ExportRuntimePackageRequest` | `PackageExportResult` | `package:export` | 是 |
| `ArchiveRuntimePackage` | `hy-designer` | `ArchiveRuntimePackageRequest` | `PackageLifecycleResult` | `package:archive` | 是 |

### 6.7 请求与响应对象

#### BuildRuntimePackageRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `projectId` | string | 是 | 工程 ID。 |
| `snapshotId` | string | 否 | 指定快照 ID；为空时由工程服务生成快照。 |
| `targetProfileId` | string | 否 | 目标部署配置 ID，用于兼容性和资源过滤。 |
| `includeResources` | bool | 是 | 是否将资源引用写入资源清单。 |
| `requestedBy` | string | 是 | 构建发起人。 |
| `idempotencyKey` | string | 是 | 幂等键。 |

#### PackageBuildResult

| 字段 | 类型 | 说明 |
|---|---|---|
| `buildId` | string | 构建记录 ID。 |
| `packageId` | string | 发布包 ID。 |
| `status` | enum | `built`、`failed`。 |
| `packagePath` | string | 发布包目录。 |
| `contentHash` | string | 包内容校验值。 |
| `warnings` | array | 非阻断提示。 |
| `errors` | array | 阻断错误。 |

#### GetRuntimePackageRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `packageId` | string | 是 | 发布包 ID。 |

#### ValidateRuntimePackageRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `packageId` | string | 是 | 发布包 ID。 |
| `validateResources` | bool | 否 | 是否检查资源引用。 |
| `validateCompatibility` | bool | 否 | 是否检查兼容性。 |

### 6.8 数据对象

| 数据对象 | 字段 |
|---|---|
| `RuntimePackage` | `packageId`、`projectId`、`snapshotId`、`projectRevision`、`packageVersion`、`status`、`manifest`、`modelBundle`、`resourceManifest`、`contentHash`、`createdBy`、`createdAt` |
| `RuntimePackageManifest` | `manifestVersion`、`packageId`、`projectId`、`snapshotId`、`projectRevision`、`assetVersions`、`resourceRefs`、`compatibility`、`modelContentHash`、`resourceContentHash`、`contentHash`、`createdAt` |
| `ModelBundle` | `projectModel`、`assetFragments`、`bindingIndex`、`adapterMappingIndex`、`ruleIndex`、`pageRefs` |
| `AssetVersionRef` | `assetId`、`assetVersion`、`assetType`、`packageId`、`status`、`contentHash` |
| `ResourceManifest` | `resources`、`contentHash`、`createdAt` |
| `PackageBuildRecord` | `buildId`、`packageId`、`projectId`、`snapshotId`、`status`、`startedAt`、`finishedAt`、`errorCode`、`message` |
| `PackageValidationResult` | `packageId`、`passed`、`blockers`、`errors`、`warnings`、`summary` |

### 6.9 状态机

| 状态 | 说明 |
|---|---|
| `building` | 构建中。 |
| `built` | 构建成功，可被部署服务读取。 |
| `failed` | 构建失败，仅保留构建记录，不作为运行输入。 |
| `exported` | 已导出包文件。 |
| `archived` | 已归档，不再作为新部署输入。 |

### 6.10 错误码

| 错误码 | 说明 |
|---|---|
| `PACKAGE_PARAM_ERROR` | 请求参数非法。 |
| `PACKAGE_PROJECT_NOT_FOUND` | 工程不存在。 |
| `PACKAGE_PROJECT_VALIDATION_FAILED` | 工程校验存在阻断项。 |
| `PACKAGE_SNAPSHOT_NOT_FOUND` | 指定工程快照不存在。 |
| `PACKAGE_ASSET_MISSING` | 工程快照引用的资产不存在。 |
| `PACKAGE_ASSET_VERSION_CONFLICT` | 工程快照引用的资产版本与资产服务返回版本不一致。 |
| `PACKAGE_ASSET_PACKAGE_INVALID` | 资产包不存在、状态不可用或校验失败。 |
| `PACKAGE_RESOURCE_MISSING` | 资源引用缺失。 |
| `PACKAGE_COMPATIBILITY_FAILED` | 兼容性校验失败。 |
| `PACKAGE_VERSION_CONFLICT` | 发布包版本或幂等键冲突。 |
| `PACKAGE_BUILD_FAILED` | 发布包构建失败。 |
| `PACKAGE_EXPORT_FAILED` | 发布包导出失败。 |
| `PACKAGE_STORAGE_ERROR` | 发布包持久化失败。 |

### 6.11 事件契约

| 事件 | 触发条件 | 主要字段 |
|---|---|---|
| `RuntimePackageBuildStarted` | 构建开始 | `buildId`、`projectId`、`snapshotId`、`requestedBy`、`startedAt` |
| `RuntimePackageBuilt` | 构建成功 | `buildId`、`packageId`、`projectId`、`snapshotId`、`contentHash`、`createdAt` |
| `RuntimePackageBuildFailed` | 构建失败 | `buildId`、`projectId`、`snapshotId`、`errorCode`、`message` |
| `RuntimePackageValidated` | 发布包校验完成 | `packageId`、`passed`、`summary` |
| `RuntimePackageExported` | 发布包导出完成 | `packageId`、`exportPath`、`contentHash` |
| `RuntimePackageArchived` | 发布包归档完成 | `packageId`、`operator`、`archivedAt` |

### 6.12 配置契约

| 配置项 | 类型 | 默认值 | 说明 |
|---|---|---|---|
| `serviceName` | string | `hy-service-engineering-package` | 服务名称。 |
| `packageRoot` | string | `/userdata/huayan/packages` | 发布包主数据目录。 |
| `exportRoot` | string | `/userdata/huayan/packages/exports` | 导出目录。 |
| `tempRoot` | string | `/userdata/huayan/temp/package` | 构建临时目录。 |
| `enableContentHash` | bool | `true` | 启用内容校验值。 |
| `maxPackageSizeMb` | int | `1024` | 单个发布包最大大小。 |
| `healthCheckEnabled` | bool | `true` | 健康检查开关。 |
| `logLevel` | string | `info` | 日志级别。 |

### 6.13 存储结构

```text
/userdata/huayan/packages/
├── packages/
│   └── <packageId>/
│       ├── package.json
│       ├── manifest.json
│       ├── model-bundle.json
│       ├── resource-manifest.json
│       ├── build-record.json
│       └── exports/
├── builds/
│   └── <buildId>.json
└── temp/
```

### 6.14 测试验收

1. `BuildRuntimePackage` 可基于 `ProjectSnapshot` 构建发布包；
2. `snapshotId` 不存在时返回 `PACKAGE_SNAPSHOT_NOT_FOUND`；
3. 工程校验失败时返回 `PACKAGE_PROJECT_VALIDATION_FAILED`；
4. 资产引用缺失时返回 `PACKAGE_ASSET_MISSING`；
5. 资产版本不一致时返回 `PACKAGE_ASSET_VERSION_CONFLICT`；
6. 资产包校验失败时返回 `PACKAGE_ASSET_PACKAGE_INVALID`；
7. 资源引用缺失时返回 `PACKAGE_RESOURCE_MISSING`；
8. 相同 `idempotencyKey` 重复构建不得生成重复发布包；
9. `RuntimePackageManifest`、`ModelBundle`、`ResourceManifest` 可落盘并重启恢复；
10. `contentHash` 对相同输入保持稳定；
11. `ExportRuntimePackage` 可生成完整导出目录；
12. `ArchiveRuntimePackage` 后包状态为 `archived`；
13. 服务支持 `--health-check`；
14. 服务支持 `--print-config`；
15. 单元测试覆盖正常构建、失败构建、幂等构建、重启恢复、导出和归档。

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

## 8. 不支持范围

1. 多用户实时协同编辑不进入 V1.0；
2. 跨节点自动弹性扩缩容不进入 V1.0；
3. 发布包签名校验采用预留字段，签名算法不在 V1.0 中实现；
4. 物理删除工程不进入 V1.0，工程生命周期以归档为终态。

## 9. 修订记录

| 版本号 | 修订内容 | 日期 |
|---|---|---|
| V1.0 | 初次编写 | 2026-07-01 |
| V1.0 | 补充运行发布包服务开发输入 | 2026-07-02 |
