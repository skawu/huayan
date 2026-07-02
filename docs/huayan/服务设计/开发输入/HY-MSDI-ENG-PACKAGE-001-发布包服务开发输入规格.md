---
Status: canonical
Language: CN
Maintainer: Huayan Project Team
Last updated: 2026-07-02
---

# 发布包服务开发输入规格

> 文档编码：HY-MSDI-ENG-PACKAGE-001  
> 文档名称：发布包服务开发输入规格  
> 状态：正式发布  
> 适用范围：`hy-service-engineering-package` 代码开发输入

## 1. 服务定位

`hy-service-engineering-package` 负责基于工程快照、资产引用、资源清单和部署目标要求生成运行发布包。该服务不修改工程模型，不管理资产主数据，不执行运行态逻辑。

## 2. 服务边界

| 项目 | 内容 |
|---|---|
| 主责 | 发布包构建、发布包校验、发布包查询、发布包导出、发布包归档。 |
| 非主责 | 工程模型编辑、资产主数据维护、部署执行、运行解释、运行状态管理。 |
| 调用方 | `hy-designer`、`hy-service-engineering-deployment`。 |
| 依赖方 | `hy-service-engineering-project`、`hy-service-engineering-asset`、`hy-service-storage-resource`、`hy-service-governance-version`。 |

## 3. 数据模型

| 对象 | 字段 |
|---|---|
| `RuntimePackage` | `packageId`、`projectId`、`snapshotId`、`projectRevision`、`packageVersion`、`status`、`modelBundle`、`assetRefs`、`resourceManifest`、`compatibility`、`contentHash`、`createdBy`、`createdAt`。 |
| `PackageBuildRequest` | `projectId`、`snapshotId`、`targetProfileId`、`includeResources`、`requestedBy`、`idempotencyKey`。 |
| `PackageBuildResult` | `packageId`、`status`、`packagePath`、`contentHash`、`warnings`、`errors`。 |
| `PackageValidationResult` | `packageId`、`passed`、`items`、`summary`。 |
| `ResourceManifest` | `resources`、`contentHash`、`createdAt`。 |

## 4. 接口契约

| 方法 | 请求对象 | 响应对象 | 权限点 | 审计 |
|---|---|---|---|---:|
| `BuildRuntimePackage` | `PackageBuildRequest` | `PackageBuildResult` | `engineering.package.build` | 是 |
| `GetRuntimePackage` | `GetRuntimePackageRequest` | `RuntimePackage` | `engineering.package.read` | 否 |
| `ListRuntimePackages` | `ListRuntimePackagesRequest` | `RuntimePackageListResult` | `engineering.package.read` | 否 |
| `ValidateRuntimePackage` | `ValidateRuntimePackageRequest` | `PackageValidationResult` | `engineering.package.validate` | 否 |
| `ExportRuntimePackage` | `ExportRuntimePackageRequest` | `PackageExportResult` | `engineering.package.export` | 是 |
| `ArchiveRuntimePackage` | `ArchiveRuntimePackageRequest` | `RuntimePackage` | `engineering.package.archive` | 是 |

## 5. 事件契约

| 事件 | 触发条件 |
|---|---|
| `RuntimePackageBuildStarted` | 发布包构建开始。 |
| `RuntimePackageBuilt` | 发布包构建成功。 |
| `RuntimePackageBuildFailed` | 发布包构建失败。 |
| `RuntimePackageValidated` | 发布包校验完成。 |
| `RuntimePackageArchived` | 发布包归档完成。 |

## 6. 错误码

| 错误码 | 说明 |
|---|---|
| `PACKAGE_PARAM_ERROR` | 请求参数非法。 |
| `PACKAGE_PROJECT_NOT_FOUND` | 工程不存在。 |
| `PACKAGE_SNAPSHOT_NOT_FOUND` | 工程快照不存在。 |
| `PACKAGE_ASSET_MISSING` | 引用资产缺失。 |
| `PACKAGE_RESOURCE_MISSING` | 资源缺失。 |
| `PACKAGE_BUILD_FAILED` | 发布包构建失败。 |
| `PACKAGE_VALIDATION_FAILED` | 发布包校验失败。 |
| `PACKAGE_EXPORT_FAILED` | 发布包导出失败。 |
| `PACKAGE_VERSION_CONFLICT` | 发布包版本冲突。 |

## 7. 配置契约

| 配置项 | 类型 | 默认值 | 说明 |
|---|---|---|---|
| `serviceName` | string | `hy-service-engineering-package` | 服务名称。 |
| `packageRoot` | string | `/userdata/huayan/packages` | 发布包目录。 |
| `tempRoot` | string | `/userdata/huayan/temp/package` | 临时目录。 |
| `enableContentHash` | bool | `true` | 启用内容校验。 |
| `maxPackageSizeMb` | int | `1024` | 包最大大小。 |
| `logLevel` | string | `info` | 日志级别。 |

## 8. 存储结构

| 路径 | 说明 |
|---|---|
| `/userdata/huayan/packages/<packageId>/package.json` | 发布包主数据。 |
| `/userdata/huayan/packages/<packageId>/model-bundle.json` | 模型包内容。 |
| `/userdata/huayan/packages/<packageId>/resource-manifest.json` | 资源清单。 |
| `/userdata/huayan/packages/<packageId>/exports/` | 导出结果目录。 |

## 9. 测试验收

1. 可基于工程快照构建发布包；
2. 快照不存在时构建失败；
3. 资产引用缺失时构建失败；
4. 资源清单可生成；
5. 内容校验值可重复计算；
6. 导出包结构完整；
7. 重启后发布包可查询；
8. 构建失败事件可产生。
