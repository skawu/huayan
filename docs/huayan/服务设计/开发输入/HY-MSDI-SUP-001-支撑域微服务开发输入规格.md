---
Status: canonical
Language: CN
Maintainer: Huayan Project Team
Last updated: 2026-07-02
---

# 支撑域微服务开发输入规格

> 文档编码：HY-MSDI-SUP-001  
> 文档名称：支撑域微服务开发输入规格  
> 状态：正式发布  
> 适用范围：storage、security、diagnostics、governance、intelligence 域后台微服务代码开发输入

## 1. 文档目的

本文档定义 Huayan 支撑域后台微服务的开发输入，包括存储、安全、诊断、治理和智能辅助服务。支撑域服务为工程域、运行域和接入域提供通用能力，不承接具体行业业务逻辑。

## 2. 服务清单

| 服务 | 主责 |
|---|---|
| `hy-service-storage-history` | 长期历史数据写入、查询、保留策略。 |
| `hy-service-storage-resource` | 资源文件元数据、资源引用、资源读写和校验。 |
| `hy-service-security-identity` | 用户、账号、令牌、会话和身份认证。 |
| `hy-service-security-permission` | 角色、权限点、授权校验和权限策略。 |
| `hy-service-diagnostics-health` | 服务健康、诊断事件、指标聚合。 |
| `hy-service-governance-audit` | 审计事件、审计查询、审计归档。 |
| `hy-service-governance-version` | 版本记录、兼容性检查、版本冻结。 |
| `hy-service-intelligence-assistant` | 智能辅助建议、问答、建模辅助结果草案。 |
| `hy-service-intelligence-analysis` | 数据分析任务、分析结果、分析报告。 |

## 3. storage-history

### 服务边界

`hy-service-storage-history` 主责长期历史数据。runtime-trend 负责短期趋势缓存，本服务负责长期保存和查询。

### 数据对象

| 对象 | 字段 |
|---|---|
| `HistoryPoint` | `tagId`、`value`、`dataType`、`quality`、`timestamp`、`source`。 |
| `HistoryWriteBatch` | `batchId`、`points`、`source`、`createdAt`。 |
| `HistoryQuery` | `tagIds`、`timeRange`、`aggregation`、`limit`。 |
| `HistoryRetentionPolicy` | `policyId`、`tagPattern`、`retentionDays`、`downsampleRule`。 |

### 接口

| 方法 | 请求 | 响应 | 权限点 | 审计 |
|---|---|---|---|---:|
| `WriteHistory` | `HistoryWriteBatch` | `HistoryWriteResult` | `storage.history.write` | 否 |
| `QueryHistory` | `HistoryQuery` | `HistoryQueryResult` | `storage.history.read` | 否 |
| `SetRetentionPolicy` | `SetRetentionPolicyRequest` | `HistoryRetentionPolicy` | `storage.history.policy.update` | 是 |
| `GetRetentionPolicy` | `GetRetentionPolicyRequest` | `HistoryRetentionPolicy` | `storage.history.policy.read` | 否 |

### 测试验收

1. 批量写入可查询；2. 时间窗口查询正确；3. 聚合查询正确；4. 保留策略可保存；5. 非法数据类型被拒绝。

## 4. storage-resource

### 服务边界

`hy-service-storage-resource` 负责资源文件元数据、资源读写、资源校验和资源引用。它不理解业务模型，不管理工程资产主数据。

### 数据对象

| 对象 | 字段 |
|---|---|
| `ResourceObject` | `resourceId`、`resourceName`、`resourceType`、`contentType`、`size`、`contentHash`、`path`、`createdAt`。 |
| `ResourceRef` | `resourceId`、`resourceVersion`、`usageType`、`ownerService`、`ownerId`。 |
| `ResourceUploadRequest` | `resourceName`、`contentType`、`ownerService`、`ownerId`、`content`。 |

### 接口

| 方法 | 请求 | 响应 | 权限点 | 审计 |
|---|---|---|---|---:|
| `UploadResource` | `ResourceUploadRequest` | `ResourceObject` | `storage.resource.upload` | 是 |
| `GetResource` | `GetResourceRequest` | `ResourceObject` | `storage.resource.read` | 否 |
| `DownloadResource` | `DownloadResourceRequest` | `ResourceDownloadResult` | `storage.resource.read` | 否 |
| `DeleteResource` | `DeleteResourceRequest` | `ResourceObject` | `storage.resource.delete` | 是 |
| `ValidateResourceRefs` | `ValidateResourceRefsRequest` | `ResourceRefValidationResult` | `storage.resource.validate` | 否 |

### 测试验收

1. 上传资源后可下载；2. 内容校验值可校验；3. 缺失资源引用可识别；4. 删除资源需要审计；5. 服务重启后资源元数据可恢复。

## 5. security-identity

### 数据对象

| 对象 | 字段 |
|---|---|
| `IdentityUser` | `userId`、`username`、`displayName`、`status`、`createdAt`。 |
| `IdentityToken` | `tokenId`、`userId`、`issuedAt`、`expiresAt`、`scopes`。 |
| `IdentitySession` | `sessionId`、`userId`、`clientId`、`createdAt`、`expiresAt`。 |

### 接口

| 方法 | 请求 | 响应 | 权限点 | 审计 |
|---|---|---|---|---:|
| `CreateUser` | `CreateUserRequest` | `IdentityUser` | `security.identity.user.create` | 是 |
| `GetUser` | `GetUserRequest` | `IdentityUser` | `security.identity.user.read` | 否 |
| `Authenticate` | `AuthenticateRequest` | `AuthenticateResult` | `security.identity.authenticate` | 是 |
| `ValidateToken` | `ValidateTokenRequest` | `TokenValidationResult` | `security.identity.token.validate` | 否 |
| `RevokeToken` | `RevokeTokenRequest` | `IdentityToken` | `security.identity.token.revoke` | 是 |

## 6. security-permission

### 数据对象

| 对象 | 字段 |
|---|---|
| `PermissionPoint` | `permissionId`、`permissionName`、`category`、`description`。 |
| `Role` | `roleId`、`roleName`、`permissions`、`status`。 |
| `PermissionPolicy` | `policyId`、`subject`、`resource`、`actions`、`effect`。 |
| `PermissionDecision` | `allowed`、`reason`、`matchedPolicy`、`checkedAt`。 |

### 接口

| 方法 | 请求 | 响应 | 权限点 | 审计 |
|---|---|---|---|---:|
| `CreateRole` | `CreateRoleRequest` | `Role` | `security.permission.role.create` | 是 |
| `UpdateRole` | `UpdateRoleRequest` | `Role` | `security.permission.role.update` | 是 |
| `CheckPermission` | `CheckPermissionRequest` | `PermissionDecision` | `security.permission.check` | 否 |
| `ListPermissions` | `ListPermissionsRequest` | `PermissionListResult` | `security.permission.read` | 否 |

## 7. diagnostics-health

### 数据对象

| 对象 | 字段 |
|---|---|
| `ServiceHealth` | `serviceName`、`instanceId`、`status`、`checkedAt`、`details`。 |
| `DiagnosticEvent` | `eventId`、`serviceName`、`severity`、`code`、`message`、`timestamp`。 |
| `ServiceMetric` | `metricName`、`value`、`unit`、`tags`、`timestamp`。 |

### 接口

| 方法 | 请求 | 响应 | 权限点 | 审计 |
|---|---|---|---|---:|
| `ReportHealth` | `ReportHealthRequest` | `ServiceHealth` | `diagnostics.health.report` | 否 |
| `GetServiceHealth` | `GetServiceHealthRequest` | `ServiceHealth` | `diagnostics.health.read` | 否 |
| `ReportDiagnosticEvent` | `ReportDiagnosticEventRequest` | `DiagnosticEvent` | `diagnostics.event.report` | 否 |
| `QueryDiagnosticEvents` | `QueryDiagnosticEventsRequest` | `DiagnosticEventListResult` | `diagnostics.event.read` | 否 |
| `ReportMetric` | `ReportMetricRequest` | `ServiceMetric` | `diagnostics.metric.report` | 否 |

## 8. governance-audit

### 数据对象

| 对象 | 字段 |
|---|---|
| `AuditEvent` | `auditId`、`operator`、`action`、`resourceType`、`resourceId`、`result`、`timestamp`、`details`。 |
| `AuditQuery` | `operator`、`action`、`resourceType`、`timeRange`、`result`、`limit`。 |

### 接口

| 方法 | 请求 | 响应 | 权限点 | 审计 |
|---|---|---|---|---:|
| `RecordAuditEvent` | `AuditEvent` | `AuditRecordResult` | `governance.audit.record` | 否 |
| `QueryAuditEvents` | `AuditQuery` | `AuditQueryResult` | `governance.audit.read` | 否 |
| `ArchiveAuditEvents` | `ArchiveAuditEventsRequest` | `AuditArchiveResult` | `governance.audit.archive` | 是 |

## 9. governance-version

### 数据对象

| 对象 | 字段 |
|---|---|
| `VersionRecord` | `recordId`、`targetType`、`targetId`、`version`、`status`、`createdAt`。 |
| `CompatibilityRule` | `ruleId`、`targetType`、`fromVersion`、`toVersion`、`compatible`、`message`。 |
| `VersionFreezeRecord` | `freezeId`、`targetType`、`targetId`、`version`、`frozenBy`、`frozenAt`。 |

### 接口

| 方法 | 请求 | 响应 | 权限点 | 审计 |
|---|---|---|---|---:|
| `RegisterVersion` | `RegisterVersionRequest` | `VersionRecord` | `governance.version.register` | 是 |
| `CheckCompatibility` | `CheckCompatibilityRequest` | `CompatibilityCheckResult` | `governance.version.check` | 否 |
| `FreezeVersion` | `FreezeVersionRequest` | `VersionFreezeRecord` | `governance.version.freeze` | 是 |
| `GetVersionRecord` | `GetVersionRecordRequest` | `VersionRecord` | `governance.version.read` | 否 |

## 10. intelligence-assistant

### 服务边界

智能辅助服务只产生建议和草案，不直接写入工程事实源、资产主数据或运行状态。写入必须经用户确认并通过对应主责服务完成。

### 数据对象

| 对象 | 字段 |
|---|---|
| `AssistantSession` | `sessionId`、`userId`、`contextRefs`、`createdAt`。 |
| `AssistantSuggestion` | `suggestionId`、`suggestionType`、`content`、`targetRef`、`confidence`、`createdAt`。 |

### 接口

| 方法 | 请求 | 响应 | 权限点 | 审计 |
|---|---|---|---|---:|
| `CreateAssistantSession` | `CreateAssistantSessionRequest` | `AssistantSession` | `intelligence.assistant.session.create` | 是 |
| `GenerateSuggestion` | `GenerateSuggestionRequest` | `AssistantSuggestion` | `intelligence.assistant.suggest` | 是 |
| `GetSuggestion` | `GetSuggestionRequest` | `AssistantSuggestion` | `intelligence.assistant.read` | 否 |

## 11. intelligence-analysis

### 数据对象

| 对象 | 字段 |
|---|---|
| `AnalysisTask` | `taskId`、`taskType`、`inputRefs`、`status`、`createdBy`、`createdAt`。 |
| `AnalysisResult` | `resultId`、`taskId`、`summary`、`data`、`createdAt`。 |

### 接口

| 方法 | 请求 | 响应 | 权限点 | 审计 |
|---|---|---|---|---:|
| `CreateAnalysisTask` | `CreateAnalysisTaskRequest` | `AnalysisTask` | `intelligence.analysis.task.create` | 是 |
| `GetAnalysisTask` | `GetAnalysisTaskRequest` | `AnalysisTask` | `intelligence.analysis.task.read` | 否 |
| `GetAnalysisResult` | `GetAnalysisResultRequest` | `AnalysisResult` | `intelligence.analysis.result.read` | 否 |
| `CancelAnalysisTask` | `CancelAnalysisTaskRequest` | `AnalysisTask` | `intelligence.analysis.task.cancel` | 是 |

## 12. 通用错误码

| 错误码 | 说明 |
|---|---|
| `SUP_PARAM_ERROR` | 参数非法。 |
| `SUP_NOT_FOUND` | 目标不存在。 |
| `SUP_PERMISSION_DENIED` | 权限不足。 |
| `SUP_STORAGE_ERROR` | 存储错误。 |
| `SUP_VERSION_CONFLICT` | 版本冲突。 |
| `SUP_DEPENDENCY_UNAVAILABLE` | 依赖不可用。 |
| `SUP_OPERATION_REJECTED` | 操作被拒绝。 |

## 13. 通用测试验收

1. 服务可启动并通过健康检查；
2. 主责数据可持久化并重启恢复；
3. 权限校验点生效；
4. 高风险操作产生审计事件；
5. 依赖服务不可用时返回明确错误；
6. 不属于本服务主责的数据不能被写入。
