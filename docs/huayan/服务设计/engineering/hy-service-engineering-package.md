# hy-service-engineering-package 服务设计说明书

> Status: review-draft  
> Service: `hy-service-engineering-package`  
> Category: `engineering`  
> Owner: Project Owner  
> Language: 标准 C++20  
> Last Updated: 2026-07-01

## 1. 文档目的

本文档定义运行发布包服务的定位、职责、交互、数据、流程、依赖、治理、诊断、部署和待评审问题。

## 2. 文档目标

明确 `RuntimePackage` 的生成主责，明确工程快照、资产引用、部署配置、版本兼容与发布包 Manifest 的关系，防止发布包生成逻辑散落在工程模型服务或运行服务中。

## 3. 适用范围

适用于发布包生成、校验、归档、查询、导出和交付前置处理的设计、实现和测试。

## 4. 术语与缩略语

| 术语 | 说明 |
|---|---|
| `ProjectSnapshot` | 工程模型服务生成的冻结工程快照。 |
| `RuntimePackage` | 可被运行服务装载的发布包。 |
| `RuntimePackageManifest` | 发布包清单，描述模型、资产、资源、部署配置和版本。 |
| `PackageBuildRecord` | 发布包构建记录。 |
| `PackageValidationResult` | 发布包校验结果。 |

## 5. 相关文档

`docs/huayan/微服务架构/`、`docs/huayan/模型与资产/`、`docs/huayan/接口与契约/engineering/package/`、`docs/huayan/交付部署/`。

## 6. 服务基本信息

| 项目 | 内容 |
|---|---|
| 服务名称 | `hy-service-engineering-package` |
| 服务中文名 | 运行发布包服务 |
| 服务类别 | `engineering` |
| 服务类型 | 后台微服务 |
| 默认开发语言 | 标准 C++20 |
| 是否允许依赖 Qt | 否 |
| 是否核心链路服务 | 是 |
| 主要调用方 | `hy-designer`、`hy-service-engineering-deployment` |
| 主要依赖服务 | `hy-service-engineering-project`、`hy-service-engineering-asset`、`hy-service-governance-version`、`hy-service-storage-resource`、`hy-service-governance-audit` |
| 主要数据对象 | `RuntimePackage`、`RuntimePackageManifest`、`PackageBuildRecord`、`PackageValidationResult` |

## 7. 架构上下文

```text
hy-service-engineering-project
→ hy-service-engineering-package
→ hy-service-engineering-deployment
→ hy-service-runtime-engine
```

本服务负责把工程快照、资产引用、资源引用、版本信息和部署上下文组装成可运行发布包。

## 8. 服务定位与设计目标

| 目标 | 说明 |
|---|---|
| 发布输入冻结 | 只基于 `ProjectSnapshot` 构建，不直接读取可变工程工作区。 |
| 发布包可追溯 | Manifest 必须记录工程版本、资产版本、构建时间和构建者。 |
| 发布包可校验 | 构建前、构建中、构建后均需校验。 |
| 发布包可交付 | 支持导出、部署服务读取、版本兼容检查。 |

## 9. 服务职责与边界

职责：发布包构建、Manifest 管理、发布包校验、发布包查询、发布包导出、构建记录、审计协同。  
边界：不管理工程事实源，不管理资产主数据，不执行运行逻辑，不执行部署动作，不保存运行态状态。

## 10. 服务状态与生命周期

启动后加载发布包索引；构建任务运行时进入 `Running`；资源服务或版本服务异常时阻断构建；停止时等待构建任务完成或安全取消。

## 11. 服务交互设计

| 方法 | 调用方 | 请求 | 响应 | 权限 | 审计 | 说明 |
|---|---|---|---|---|---|---|
| `BuildRuntimePackage` | `hy-designer` | `BuildRuntimePackageRequest` | `RuntimePackageSummary` | `package:build` | 是 | 构建运行发布包。 |
| `ValidateRuntimePackage` | designer/deployment | `ValidateRuntimePackageRequest` | `PackageValidationResult` | `package:validate` | 是 | 校验发布包。 |
| `GetRuntimePackage` | designer/deployment/runtime | `GetRuntimePackageRequest` | `RuntimePackageManifest` | `package:read` | 否 | 查询发布包。 |
| `ExportRuntimePackage` | `hy-designer` | `ExportRuntimePackageRequest` | `PackageExportResult` | `package:export` | 是 | 导出发布包。 |
| `DeprecateRuntimePackage` | `hy-designer` | `DeprecateRuntimePackageRequest` | `PackageLifecycleResult` | `package:deprecate` | 是 | 废弃发布包。 |

事件：`RuntimePackageBuilt`、`RuntimePackageValidated`、`RuntimePackageExported`、`RuntimePackageDeprecated`。

## 12. 数据设计

本服务拥有 `RuntimePackage`、`RuntimePackageManifest`、`PackageBuildRecord`、`PackageValidationResult`；读取 `ProjectSnapshot`、`EngineeringAsset`、资源引用、版本兼容结果；不得修改工程事实、资产主数据和运行状态。

## 13. 数据存储与迁移设计

发布包 Manifest、构建记录和校验结果必须持久化；发布包文件可以由资源存储服务或包存储目录承载；Manifest 必须包含 `schemaVersion` 和 `packageVersion`。

## 14. 数据一致性与事务设计

构建任务采用任务状态机；构建成功前不得发布可部署状态；构建记录、Manifest、包文件之间采用快照一致和补偿清理。

## 15. 功能设计

发布包构建、发布包校验、Manifest 生成、资源引用收敛、资产版本冻结、发布包查询、导出、废弃。

## 16. 核心流程设计

```text
BuildRuntimePackage
→ 请求 ProjectSnapshot
→ 校验工程和资产版本
→ 收敛资源引用
→ 生成 RuntimePackageManifest
→ 写入发布包
→ 发布 RuntimePackageBuilt
→ 记录审计
```

## 17. 服务依赖设计

依赖工程模型服务获取快照；依赖资产服务解析资产；依赖版本治理服务判断兼容；依赖资源服务收敛文件；依赖审计和诊断服务。

## 18. 配置设计

| 配置项 | 默认值 | 说明 |
|---|---|---|
| `package.output.root` | `/userdata/huayan/packages` | 发布包输出目录。 |
| `package.build.concurrent` | `2` | 并发构建任务数。 |
| `package.validation.strict` | `true` | 是否严格校验。 |

## 19. 权限与安全设计

权限点包括 `package:build`、`package:read`、`package:validate`、`package:export`、`package:deprecate`。导出发布包必须校验权限并记录审计。

## 20. 审计设计

构建、校验、导出、废弃和构建失败必须审计。

## 21. 服务治理设计

构建类重任务限流，依赖调用设置超时，支持构建任务取消和任务状态查询。

## 22. 弹性与故障隔离设计

构建任务与查询请求隔离；资源服务异常时构建失败并清理临时文件；审计失败进入补偿队列。

## 23. 可观测性设计

指标：构建耗时、构建失败数、包大小、资源收敛失败数、版本不兼容数、构建队列长度。

## 24. 健康检查与诊断设计

检查包存储、构建队列、工程服务、资产服务、资源服务、版本服务。诊断事件：`PackageBuildFailed`、`PackageManifestInvalid`、`PackageVersionIncompatible`。

## 25. 部署与运行环境设计

进程名 `hy-service-engineering-package`，数据目录 `/userdata/huayan/packages`，日志目录 `/userdata/huayan/logs/hy-service-engineering-package`。

## 26. 服务实例与多实例策略

默认有状态单实例；目标态可按工程或包构建任务分片；同一工程版本的同一构建策略应幂等。

## 27. 异常处理与可靠性设计

快照缺失、资源缺失、版本不兼容、Manifest 写入失败、包文件写入失败均阻断构建并返回明确错误。

## 28. 性能与容量要求

待评审，重点评估大工程构建、资源收敛、发布包导出和并发构建。

## 29. 版本与兼容设计

发布包 Manifest、模型 Schema、资产版本、服务版本必须进入兼容校验；不兼容包不得部署。

## 30. 测试要求

覆盖构建成功、校验失败、资源缺失、版本不兼容、构建幂等、导出、废弃、重启恢复。

## 31. 运行手册

构建失败检查快照、资产、资源、版本；包索引损坏进入维护模式重建；临时文件残留按清理策略处理。

## 32. 设计约束

不得直接编辑工程模型；不得执行运行逻辑；不得绕过版本兼容；不得把发布包 Manifest 字段私自固化为运行解释语义。

## 33. 待评审问题

| 编号 | 问题 | 当前建议 |
|---|---|---|
| Q-001 | RuntimePackage 文件格式 | 进入模型与资产和交付部署文档。 |
| Q-002 | 发布包是否签名 | 安全和交付部署评审。 |
| Q-003 | 快照由谁长期保存 | 当前建议本服务保存发布包，工程服务保留快照来源。 |

## 34. 修订记录

| 版本 | 日期 | 修改内容 | 修改人 |
|---|---|---|---|
| v0.1 | 2026-07-01 | 初始 review-draft | Project Owner |
