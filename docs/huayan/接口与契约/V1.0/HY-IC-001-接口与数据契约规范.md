# 接口与数据契约规范

> 文档编码：HY-IC-001  
> 文档名称：接口与数据契约规范  
> 版本号：V1.0  
> 修订内容：初次编写  
> 状态：正式发布  
> 适用范围：Huayan 后台服务 API、事件、错误、配置和权限点  
> 更新日期：2026-07-01

## 1. 文档目的

本文档定义 Huayan V1.0 后台服务统一接口、事件、错误、配置和权限契约规则。

## 2. API 契约规则

所有服务 API 必须包含：方法名、请求对象、响应对象、错误返回、权限点、审计要求和幂等键。API 名称采用 PascalCase，请求对象以 `Request` 结尾，响应对象以 `Result`、`Summary`、`List` 或具体领域对象结尾。

## 3. 统一错误结构

| 字段 | 类型 | 说明 |
|---|---|---|
| `code` | string | 错误码。 |
| `category` | string | 错误分类。 |
| `message` | string | 错误描述。 |
| `details` | object | 结构化详情。 |
| `requestId` | string | 请求标识。 |
| `operationId` | string | 操作标识。 |

## 4. 错误分类

| 分类 | 说明 |
|---|---|
| `PARAM_ERROR` | 请求参数错误。 |
| `DATA_ERROR` | 数据不存在、版本冲突、引用错误。 |
| `PERMISSION_ERROR` | 权限不足。 |
| `DEPENDENCY_ERROR` | 依赖服务不可用。 |
| `RUNTIME_ERROR` | 服务运行异常。 |
| `COMPATIBILITY_ERROR` | 版本兼容失败。 |

## 5. 统一事件结构

| 字段 | 类型 | 说明 |
|---|---|---|
| `eventId` | string | 事件唯一标识。 |
| `eventType` | string | 事件类型。 |
| `eventVersion` | string | 事件版本。 |
| `sourceService` | string | 来源服务。 |
| `occurredAt` | datetime | 发生时间。 |
| `correlationId` | string | 关联操作标识。 |
| `payload` | object | 事件载荷。 |

## 6. 权限点规则

权限点命名采用：

```text
{resource}:{operation}
```

示例：`project:create`、`project:update`、`package:build`、`runtime:start`、`action:execute`。

## 7. 配置契约规则

配置项必须包含：名称、类型、默认值、是否必需、是否支持热更新、变更影响。服务配置文件统一放置于 `/userdata/huayan/config/{service-name}.yaml`。

## 8. 工程模型服务契约 V1.0

| 方法 | 请求 | 响应 | 错误码 |
|---|---|---|---|
| `CreateProject` | `CreateProjectRequest(projectName, description, initMode, assetPackageRef)` | `ProjectSummary(projectId, projectName, currentRevision, status)` | `PROJECT_CREATE_FAILED` |
| `GetProject` | `GetProjectRequest(projectId, revision, scope)` | `ProjectDocument` | `PROJECT_NOT_FOUND` |
| `UpdateProjectModel` | `UpdateProjectModelRequest(projectId, baseRevision, changeSet, operator)` | `ProjectUpdateResult(projectId, newRevision, changeSummary)` | `PROJECT_VERSION_CONFLICT` |
| `ValidateProject` | `ValidateProjectRequest(projectId, revision, validationProfile)` | `ModelValidationResult` | `PROJECT_VALIDATION_FAILED` |
| `GenerateProjectSnapshot` | `GenerateProjectSnapshotRequest(projectId, revision, snapshotProfile)` | `ProjectSnapshot` | `SNAPSHOT_GENERATION_FAILED` |

## 9. 服务间依赖契约 V1.0

| 被调用服务 | 方法 | 请求 | 响应 |
|---|---|---|---|
| `hy-service-engineering-asset` | `ResolveAssetReference` | `ResolveAssetReferenceRequest` | `ResolvedAssetReference` |
| `hy-service-governance-version` | `CheckCompatibility` | `CheckCompatibilityRequest` | `CompatibilityResult` |
| `hy-service-storage-resource` | `CheckResourceRef` | `CheckResourceRefRequest` | `ResourceCheckResult` |
| `hy-service-security-permission` | `Authorize` | `PermissionContext` | `PermissionDecision` |
| `hy-service-governance-audit` | `AppendAuditRecord` | `AuditRecord` | `AuditAppendResult` |
| `hy-service-diagnostics-health` | `ReportDiagnosticEvent` | `DiagnosticEvent` | `DiagnosticReportResult` |

## 10. V1.0 不支持范围

1. 不支持未登记的自由格式接口；
2. 不支持无版本事件；
3. 不支持绕过权限点的写接口；
4. 不支持服务间直接访问对方私有存储。

## 11. 修订记录

| 版本号 | 修订内容 | 日期 |
|---|---|---|
| V1.0 | 初次编写 | 2026-07-01 |
