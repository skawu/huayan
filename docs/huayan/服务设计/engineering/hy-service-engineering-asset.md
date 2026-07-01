# hy-service-engineering-asset 服务设计说明书

> Status: review-draft  
> Service: `hy-service-engineering-asset`  
> Category: `engineering`  
> Owner: Project Owner  
> Language: 标准 C++20  
> Last Updated: 2026-07-01

## 1. 文档目的

本文档定义工程资产服务的服务定位、职责边界、交互方法、数据归属、依赖关系、核心流程、运行约束和待评审问题。

## 2. 文档目标

1. 明确工程资产、资产模板、资产包的主责服务；
2. 明确资产创建、查询、发布、导入、导出、版本冻结和废弃流程；
3. 明确工程模型服务、发布包服务、版本治理服务、资源存储服务与本服务的交互边界；
4. 明确本服务不承担工程事实源、不承担运行状态、不承担底层资源文件存储。

## 3. 适用范围

适用于 `hy-service-engineering-asset` 的架构设计、详细设计、接口设计、编码实现、测试和运维维护。

## 4. 术语与缩略语

| 术语 | 说明 |
|---|---|
| `EngineeringAsset` | 可复用工程资产，包括对象模板、点位模板、页面模板、规则模板、告警模板、接入模板等。 |
| `AssetPackage` | 一组可导入、可导出、可版本化、可复用的工程资产集合。 |
| `AssetManifest` | 资产包清单，描述资产、依赖、版本、资源引用和兼容信息。 |
| `AssetReference` | 工程对资产或资产包的引用关系。 |
| `AssetVersion` | 资产版本，描述资产内容变更和兼容关系。 |

## 5. 相关文档

| 文档 | 关系 |
|---|---|
| `docs/huayan/微服务架构/` | 服务类别、命名和总体边界。 |
| `docs/huayan/模型与资产/07-工程资产与资产包规范.md` | 资产和资产包模型定义。 |
| `docs/huayan/接口与契约/engineering/asset/` | 字段级接口契约。 |

## 6. 服务基本信息

| 项目 | 内容 |
|---|---|
| 服务名称 | `hy-service-engineering-asset` |
| 服务中文名 | 工程资产服务 |
| 服务类别 | `engineering` |
| 服务类型 | 后台微服务 |
| 运行形态 | 独立后台进程 |
| 默认开发语言 | 标准 C++20 |
| 是否允许依赖 Qt | 否 |
| 是否核心链路服务 | 是 |
| 主要调用方 | `hy-designer`、`hy-service-engineering-project`、`hy-service-engineering-package` |
| 主要依赖服务 | `hy-service-storage-resource`、`hy-service-governance-version`、`hy-service-security-permission`、`hy-service-governance-audit` |
| 主要数据对象 | `EngineeringAsset`、`AssetPackage`、`AssetManifest`、`AssetVersion`、`AssetDependency` |

## 7. 架构上下文

```text
hy-designer / hy-service-engineering-project
→ hy-service-engineering-asset
→ hy-service-storage-resource / hy-service-governance-version
```

本服务是资产主数据服务。工程模型服务只记录资产引用，资产内容、资产包、资产版本和资产依赖由本服务主责管理。

## 8. 服务定位与设计目标

| 目标编号 | 设计目标 | 说明 |
|---|---|---|
| G-001 | 资产主数据统一 | 所有可复用工程资产统一由本服务管理。 |
| G-002 | 支持资产沉淀 | 支持从工程内容沉淀对象模板、页面模板、规则模板等资产。 |
| G-003 | 支持资产包复用 | 支持资产包导入、导出、发布、引用和版本冻结。 |
| G-004 | 支持版本兼容 | 资产版本变化必须可追踪、可判断兼容。 |
| G-005 | 保持通用 | 不把具体行业、场景或业务对象写入核心服务边界。 |

## 9. 服务职责与边界

| 职责 | 说明 |
|---|---|
| 资产管理 | 创建、读取、更新、废弃 `EngineeringAsset`。 |
| 资产包管理 | 管理 `AssetPackage`、`AssetManifest`、资产依赖和资源引用。 |
| 资产版本管理 | 维护资产版本、兼容关系和发布状态。 |
| 资产引用解析 | 为工程模型服务提供资产引用解析能力。 |
| 资产导入导出 | 提供资产包导入、导出入口，底层文件由资源存储服务处理。 |

| 边界 | 归属对象 |
|---|---|
| 当前工程事实源 | `hy-service-engineering-project` |
| 运行发布包生成 | `hy-service-engineering-package` |
| 资源文件底层存储 | `hy-service-storage-resource` |
| 版本兼容裁决 | `hy-service-governance-version` |
| 运行态状态 | `hy-service-runtime-state` |

## 10. 服务状态与生命周期

启动时加载资产索引和资产包清单；运行时提供资产查询、版本解析和导入导出能力；依赖资源服务或版本服务异常时进入降级状态，资产查询可继续，资产导入导出、发布和兼容校验阻断。

## 11. 服务交互设计

| 方法名称 | 交互方式 | 调用方 | 请求数据 | 响应数据 | 权限 | 审计 | 说明 |
|---|---|---|---|---|---|---|---|
| `CreateAsset` | API | `hy-designer` | `CreateAssetRequest` | `AssetSummary` | `asset:create` | 是 | 创建工程资产。 |
| `GetAsset` | API | project/package | `GetAssetRequest` | `EngineeringAsset` | `asset:read` | 否 | 查询资产。 |
| `ListAssets` | API | `hy-designer` | `ListAssetsRequest` | `AssetList` | `asset:read` | 否 | 查询资产列表。 |
| `CreateAssetPackage` | API | `hy-designer` | `CreateAssetPackageRequest` | `AssetPackageSummary` | `asset-package:create` | 是 | 创建资产包。 |
| `ResolveAssetReference` | API | project/package | `ResolveAssetReferenceRequest` | `ResolvedAssetReference` | 系统内部 | 否 | 解析工程资产引用。 |
| `ImportAssetPackage` | API/File | `hy-designer` | `ImportAssetPackageRequest` | `AssetPackageImportResult` | `asset-package:import` | 是 | 导入资产包。 |
| `ExportAssetPackage` | API/File | `hy-designer` | `ExportAssetPackageRequest` | `AssetPackageExportResult` | `asset-package:export` | 是 | 导出资产包。 |
| `DeprecateAsset` | API | `hy-designer` | `DeprecateAssetRequest` | `AssetLifecycleResult` | `asset:deprecate` | 是 | 废弃资产。 |

事件：`AssetCreated`、`AssetUpdated`、`AssetPackagePublished`、`AssetPackageImported`、`AssetDeprecated`。

## 12. 数据设计

本服务拥有：`EngineeringAsset`、`AssetPackage`、`AssetManifest`、`AssetVersion`、`AssetDependency`。  
本服务读取：资源引用、版本兼容结果、权限判断。  
本服务不得修改：`ProjectDocument`、`RuntimeState`、`ResourceFile`、`PermissionPolicy`、`AuditRecord`。

## 13. 数据存储与迁移设计

资产和资产包清单应持久化并支持版本迁移；资产包资源文件通过 `hy-service-storage-resource` 管理；资产 Manifest 必须包含 `schemaVersion`、`packageVersion`、`dependencies`、`resources` 和 `compatibility`。

## 14. 数据一致性与事务设计

资产创建、资产版本发布和资产包 Manifest 更新应在本服务内部保持强一致；资产包导入导出与资源文件处理采用最终一致和补偿机制；资产引用解析按指定资产版本保持快照一致。

## 15. 功能设计

核心功能包括资产管理、资产包管理、资产版本管理、资产引用解析、资产依赖检查、资产导入导出、资产废弃和资产兼容校验。

## 16. 核心流程设计

```text
资产包导入
→ 校验 Manifest
→ 校验资源引用
→ 校验版本兼容
→ 写入资产包和资产版本
→ 发布 AssetPackageImported
→ 记录审计
```

## 17. 服务依赖设计

依赖资源存储服务处理资产包文件和资源引用；依赖版本治理服务判断资产兼容；依赖权限服务授权；依赖审计服务记录关键操作。

## 18. 配置设计

| 配置项 | 默认值 | 说明 |
|---|---|---|
| `asset.storage.root` | `/userdata/huayan/assets` | 资产数据目录。 |
| `asset.package.max.size.mb` | `1024` | 资产包最大容量。 |
| `asset.version.strict` | `true` | 是否启用严格版本兼容。 |

## 19. 权限与安全设计

权限点包括：`asset:create`、`asset:read`、`asset:update`、`asset:deprecate`、`asset-package:create`、`asset-package:import`、`asset-package:export`。导入资产包必须校验 Manifest、资源引用和版本兼容。

## 20. 审计设计

创建、修改、发布、导入、导出、废弃资产和资产包必须审计。

## 21. 服务治理设计

支持服务注册、依赖超时、导入导出限流、资产包发布契约治理和降级策略。

## 22. 弹性与故障隔离设计

资产查询与导入导出任务隔离；资源服务不可用时阻断导入导出；版本服务不可用时阻断资产发布和兼容校验。

## 23. 可观测性设计

指标包括资产数量、资产包数量、导入导出耗时、资产引用解析失败数、资源引用异常数和版本兼容失败数。

## 24. 健康检查与诊断设计

检查资产索引、资产存储、资源服务、版本服务和审计服务。诊断事件包括 `AssetPackageInvalid`、`AssetReferenceBroken`、`AssetVersionIncompatible`。

## 25. 部署与运行环境设计

进程名 `hy-service-engineering-asset`，默认数据目录 `/userdata/huayan/assets`，日志目录 `/userdata/huayan/logs/hy-service-engineering-asset`。

## 26. 服务实例与多实例策略

默认有状态单实例；目标态可按资产包分片；同一资产包版本发布必须串行。

## 27. 异常处理与可靠性设计

无效 Manifest、资源缺失、版本不兼容、权限不足、审计失败均返回明确错误码；审计失败进入补偿队列。

## 28. 性能与容量要求

待性能评审确定，重点评估资产包导入导出、资产解析和大规模资产列表查询。

## 29. 版本与兼容设计

资产 Schema、资产包 Manifest、API、事件、配置均需版本化；不兼容资产版本不得被静默引用。

## 30. 测试要求

覆盖资产创建、资产包导入导出、版本兼容、资源缺失、资产引用解析、权限失败、审计失败和迁移测试。

## 31. 运行手册

资产索引损坏时进入维护模式并重建索引；资源服务不可用时阻断导入导出；版本不兼容时阻断发布或引用。

## 32. 设计约束

不得保存工程事实源；不得保存运行态实时值；不得绕过资源服务管理底层文件；不得把行业模板写死在核心服务逻辑中。

## 33. 待评审问题

| 编号 | 问题 | 当前建议 |
|---|---|---|
| Q-001 | 资产包 Manifest 字段级结构 | 进入模型与资产 Schema。 |
| Q-002 | 资产包是否支持签名 | 交付部署和安全文档评审。 |
| Q-003 | 资产依赖冲突如何解决 | 进入版本治理设计。 |

## 34. 修订记录

| 版本 | 日期 | 修改内容 | 修改人 |
|---|---|---|---|
| v0.1 | 2026-07-01 | 初始 review-draft | Project Owner |
