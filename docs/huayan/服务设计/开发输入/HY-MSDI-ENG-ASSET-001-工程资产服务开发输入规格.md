---
Status: canonical
Language: CN
Maintainer: Huayan Project Team
Last updated: 2026-07-02
---

# 工程资产服务开发输入规格

> 文档编码：HY-MSDI-ENG-ASSET-001  
> 文档名称：工程资产服务开发输入规格  
> 状态：正式发布  
> 适用范围：`hy-service-engineering-asset` 代码开发输入

## 1. 服务定位

`hy-service-engineering-asset` 是 Huayan 工程资产主数据服务，负责管理可复用工程资产、资产包、资产清单、资产依赖、资产资源引用、设备套件和行业模板。

该服务不修改工程事实源，不保存运行状态，不管理底层资源文件内容，不生成运行发布包。

## 2. 服务边界

| 项目 | 内容 |
|---|---|
| 主责 | 资产创建、资产更新、资产查询、资产发布、资产废弃、资产包创建、资产包导入、资产包导出、资产包实例化、资产依赖校验。 |
| 非主责 | 工程模型保存、运行状态管理、协议采集、长期历史、资源文件二进制存储、发布包生成。 |
| 调用方 | `hy-designer`、`hy-service-engineering-project`、`hy-service-engineering-package`。 |
| 依赖方 | `hy-service-storage-resource`、`hy-service-governance-version`、`hy-service-security-permission`、`hy-service-governance-audit`。 |

## 3. 数据模型

### 3.1 EngineeringAsset

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `assetId` | string | 是 | 资产唯一标识。 |
| `assetName` | string | 是 | 资产名称。 |
| `assetType` | string | 是 | 资产类型。 |
| `assetVersion` | string | 是 | 资产版本。 |
| `status` | string | 是 | `draft`、`released`、`deprecated`、`archived`。 |
| `modelPayload` | object | 是 | 资产包含的模型片段。 |
| `resourceRefs` | array | 否 | 资源引用。 |
| `dependencies` | array | 否 | 资产依赖。 |
| `compatibility` | object | 否 | 兼容性声明。 |
| `metadata` | object | 是 | 创建人、更新人、时间、标签、行业、场景。 |

### 3.2 AssetPackage

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `packageId` | string | 是 | 资产包唯一标识。 |
| `packageName` | string | 是 | 资产包名称。 |
| `packageType` | string | 是 | `asset-package`、`device-kit`、`industry-template`。 |
| `packageVersion` | string | 是 | 资产包版本。 |
| `status` | string | 是 | `draft`、`released`、`deprecated`、`archived`。 |
| `manifest` | object | 是 | 资产包清单。 |
| `assetRefs` | array | 是 | 包内资产引用。 |
| `resourceRefs` | array | 否 | 包级资源引用。 |
| `entryPoints` | array | 否 | 实例化入口。 |
| `compatibility` | object | 否 | 兼容性声明。 |

### 3.3 AssetManifest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `manifestVersion` | string | 是 | 清单结构版本。 |
| `packageId` | string | 是 | 所属资产包。 |
| `packageType` | string | 是 | 包类型。 |
| `assets` | array | 是 | 包内资产清单。 |
| `dependencies` | array | 否 | 外部依赖。 |
| `resources` | array | 否 | 资源清单。 |
| `checksum` | string | 否 | 包内容校验值。 |
| `createdAt` | int64 | 是 | 清单生成时间。 |

## 4. 资产类型

| assetType | 说明 | 实例化结果 |
|---|---|---|
| `component-asset` | 组件资产 | `PageModel`、`BindingModel`、`ResourceRef`。 |
| `object-template` | 对象模板 | `ObjectModel`。 |
| `tag-template` | 点位模板 | `TagModel`。 |
| `page-template` | 页面模板 | `PageModel`、`BindingModel`。 |
| `rule-template` | 规则模板 | `RuleModel`、`EventModel`。 |
| `alarm-template` | 告警模板 | `AlarmModel`。 |
| `trend-template` | 趋势模板 | `TrendModel`。 |
| `adapter-template` | 接入模板 | `AdapterMappingModel`。 |

## 5. 资产包类型

| packageType | 说明 | 是否可直接创建工程 |
|---|---|---:|
| `asset-package` | 普通资产集合。 | 否 |
| `device-kit` | 设备套件，包含对象、点位、动作、告警、趋势、页面片段和接入模板。 | 否 |
| `industry-template` | 行业模板，包含场景、设备套件、页面模板、规则模板和工程初始化参数。 | 是 |

## 6. 接口契约

| 方法 | 请求对象 | 响应对象 | 权限点 | 审计 |
|---|---|---|---|---:|
| `CreateAsset` | `CreateAssetRequest` | `EngineeringAsset` | `engineering.asset.create` | 是 |
| `UpdateAsset` | `UpdateAssetRequest` | `EngineeringAsset` | `engineering.asset.update` | 是 |
| `GetAsset` | `GetAssetRequest` | `EngineeringAsset` | `engineering.asset.read` | 否 |
| `ListAssets` | `ListAssetsRequest` | `AssetListResult` | `engineering.asset.read` | 否 |
| `ReleaseAsset` | `ReleaseAssetRequest` | `EngineeringAsset` | `engineering.asset.release` | 是 |
| `DeprecateAsset` | `DeprecateAssetRequest` | `EngineeringAsset` | `engineering.asset.deprecate` | 是 |
| `CreateAssetPackage` | `CreateAssetPackageRequest` | `AssetPackage` | `engineering.asset.package.create` | 是 |
| `UpdateAssetPackage` | `UpdateAssetPackageRequest` | `AssetPackage` | `engineering.asset.package.update` | 是 |
| `GetAssetPackage` | `GetAssetPackageRequest` | `AssetPackage` | `engineering.asset.package.read` | 否 |
| `ListAssetPackages` | `ListAssetPackagesRequest` | `AssetPackageListResult` | `engineering.asset.package.read` | 否 |
| `ReleaseAssetPackage` | `ReleaseAssetPackageRequest` | `AssetPackage` | `engineering.asset.package.release` | 是 |
| `ImportAssetPackage` | `ImportAssetPackageRequest` | `AssetPackageImportResult` | `engineering.asset.package.import` | 是 |
| `ExportAssetPackage` | `ExportAssetPackageRequest` | `AssetPackageExportResult` | `engineering.asset.package.export` | 是 |
| `ValidateAssetPackage` | `ValidateAssetPackageRequest` | `AssetPackageValidationResult` | `engineering.asset.package.validate` | 否 |
| `InstantiateAssetPackage` | `InstantiateAssetPackageRequest` | `AssetInstantiationResult` | `engineering.asset.package.instantiate` | 是 |
| `CheckAssetDependency` | `CheckAssetDependencyRequest` | `AssetDependencyCheckResult` | `engineering.asset.read` | 否 |

## 7. 关键请求对象

### CreateAssetRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `assetName` | string | 是 | 资产名称。 |
| `assetType` | string | 是 | 资产类型。 |
| `modelPayload` | object | 是 | 模型片段。 |
| `resourceRefs` | array | 否 | 资源引用。 |
| `dependencies` | array | 否 | 依赖声明。 |
| `createdBy` | string | 是 | 创建人。 |
| `idempotencyKey` | string | 是 | 幂等键。 |

### UpdateAssetRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `assetId` | string | 是 | 资产 ID。 |
| `baseVersion` | string | 是 | 基础版本。 |
| `modelPayload` | object | 是 | 更新后的模型片段。 |
| `resourceRefs` | array | 否 | 资源引用。 |
| `changeSummary` | string | 是 | 变更摘要。 |
| `updatedBy` | string | 是 | 更新人。 |

### InstantiateAssetPackageRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `packageId` | string | 是 | 资产包 ID。 |
| `packageVersion` | string | 是 | 资产包版本。 |
| `entryPointId` | string | 否 | 实例化入口。 |
| `targetProjectId` | string | 是 | 目标工程。 |
| `parameters` | object | 否 | 实例化参数。 |
| `requestedBy` | string | 是 | 请求人。 |

## 8. 事件契约

| 事件 | 触发条件 |
|---|---|
| `AssetCreated` | 创建资产成功。 |
| `AssetUpdated` | 更新资产成功。 |
| `AssetReleased` | 发布资产成功。 |
| `AssetDeprecated` | 废弃资产成功。 |
| `AssetPackageCreated` | 创建资产包成功。 |
| `AssetPackageReleased` | 发布资产包成功。 |
| `AssetPackageImported` | 导入资产包成功。 |
| `AssetPackageInstantiated` | 实例化资产包成功。 |

## 9. 错误码

| 错误码 | 说明 |
|---|---|
| `ASSET_PARAM_ERROR` | 资产参数非法。 |
| `ASSET_NOT_FOUND` | 资产不存在。 |
| `ASSET_VERSION_CONFLICT` | 资产版本冲突。 |
| `ASSET_TYPE_UNSUPPORTED` | 不支持的资产类型。 |
| `ASSET_DEPENDENCY_MISSING` | 缺少依赖资产。 |
| `ASSET_RESOURCE_MISSING` | 缺少资源引用。 |
| `ASSET_PACKAGE_INVALID` | 资产包结构非法。 |
| `ASSET_PACKAGE_NOT_FOUND` | 资产包不存在。 |
| `ASSET_PACKAGE_VERSION_CONFLICT` | 资产包版本冲突。 |
| `ASSET_PACKAGE_IMPORT_FAILED` | 资产包导入失败。 |
| `ASSET_PACKAGE_EXPORT_FAILED` | 资产包导出失败。 |
| `ASSET_INSTANTIATION_FAILED` | 资产实例化失败。 |

## 10. 配置契约

| 配置项 | 类型 | 默认值 | 说明 |
|---|---|---|---|
| `serviceName` | string | `hy-service-engineering-asset` | 服务名称。 |
| `storageRoot` | string | `/userdata/huayan/assets` | 资产主数据目录。 |
| `packageRoot` | string | `/userdata/huayan/asset-packages` | 资产包目录。 |
| `tempRoot` | string | `/userdata/huayan/temp/asset` | 导入导出临时目录。 |
| `maxPackageSizeMb` | int | `512` | 单个资产包最大大小。 |
| `enablePackageChecksum` | bool | `true` | 是否启用包校验。 |
| `logLevel` | string | `info` | 日志级别。 |

## 11. 存储结构

```text
/userdata/huayan/assets/
├── assets/
│   └── <assetId>/
│       ├── asset.json
│       └── versions/
├── packages/
│   └── <packageId>/
│       ├── package.json
│       ├── manifest.json
│       ├── assets/
│       ├── resources/
│       └── versions/
└── imports/
```

## 12. 测试验收

1. 创建资产后可读取；
2. 更新资产时检测版本冲突；
3. 资产发布后状态不可被普通更新覆盖；
4. 创建资产包后可读取 manifest；
5. 资产包依赖缺失时校验失败；
6. 导入资产包后可查询资产包和包内资产；
7. 导出资产包后文件结构完整；
8. 实例化设备套件后返回对象、点位、动作、告警、趋势和接入映射片段；
9. 实例化行业模板后返回工程初始化模型片段；
10. 服务重启后资产、资产包和 manifest 可恢复。
