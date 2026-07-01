# 支撑域服务设计说明书

> 文档编码：HY-SD-SUP-001  
> 文档名称：支撑域服务设计说明书  
> 版本号：V1.0  
> 修订内容：初次编写  
> 状态：正式发布  
> 适用范围：Huayan storage、security、diagnostics、governance、intelligence 域后台微服务  
> 更新日期：2026-07-01

## 1. 文档目的

本文档定义 Huayan 支撑域后台微服务的服务定位、职责边界、交互接口、数据对象、事件、部署和测试要求。

## 2. 架构原则

支撑域服务为工程域、运行域和接入域提供存储、安全、诊断、治理和智能辅助能力，不越权修改工程事实源，不绕过权限审计，不替代运行决策主链路。

## 3. 服务清单

| 服务编码 | 服务名称 | 中文名 |
|---|---|---|
| HY-SD-ST-HISTORY-019 | `hy-service-storage-history` | 历史存储服务 |
| HY-SD-ST-RESOURCE-020 | `hy-service-storage-resource` | 资源存储服务 |
| HY-SD-SEC-IDENTITY-021 | `hy-service-security-identity` | 身份服务 |
| HY-SD-SEC-PERMISSION-022 | `hy-service-security-permission` | 权限服务 |
| HY-SD-DIAG-HEALTH-023 | `hy-service-diagnostics-health` | 健康诊断服务 |
| HY-SD-GOV-AUDIT-024 | `hy-service-governance-audit` | 审计治理服务 |
| HY-SD-GOV-VERSION-025 | `hy-service-governance-version` | 版本治理服务 |
| HY-SD-INT-ASSISTANT-026 | `hy-service-intelligence-assistant` | 智能辅助服务 |
| HY-SD-INT-ANALYSIS-027 | `hy-service-intelligence-analysis` | 智能分析服务 |

## 4. HY-SD-ST-HISTORY-019 历史存储服务

| 项目 | 内容 |
|---|---|
| 服务定位 | 负责运行历史、趋势归档、事件归档、动作结果归档的写入、查询和保留策略。 |
| 非主责 | 当前实时状态、工程模型、资源文件。 |
| 接口 | `WriteHistory`、`BatchWriteHistory`、`QueryHistory`、`QueryEventHistory`、`QueryActionHistory`、`ApplyRetentionPolicy` |
| 数据对象 | `HistoryRecord(id, source, value, quality, timestamp)`、`TrendHistoryRecord(seriesId, samples)`、`EventHistoryRecord(eventId, type, payload, occurredAt)`、`ActionHistoryRecord(executionId, result, finishedAt)`、`RetentionPolicy(policyId, duration, action)` |
| 事件 | `HistoryWritten`、`HistoryWriteFailed`、`RetentionApplied`、`HistoryStorageDegraded` |
| 部署 | 进程名 `hy-service-storage-history`，数据目录 `/userdata/huayan/history` |
| 测试 | 写入、批量写入、查询、保留策略、存储不可用、重启恢复 |

## 5. HY-SD-ST-RESOURCE-020 资源存储服务

| 项目 | 内容 |
|---|---|
| 服务定位 | 负责工程资源文件、图标、图片、附件、导入导出文件和发布包相关文件引用的统一存储。 |
| 非主责 | 工程语义、工程资产主数据、运行历史。 |
| 接口 | `CreateResourceRef`、`GetResource`、`CheckResourceRef`、`ExportResourceBundle`、`DeleteResourceRef` |
| 数据对象 | `ResourceRef(resourceId, uri, checksum, mediaType)`、`ResourceMetadata(resourceId, size, createdAt, owner)`、`ResourceBundle(bundleId, resources)`、`ResourceCheckResult(valid, missingRefs)` |
| 事件 | `ResourceCreated`、`ResourceRefBroken`、`ResourceDeleted`、`ResourceStorageDegraded` |
| 部署 | 进程名 `hy-service-storage-resource`，数据目录 `/userdata/huayan/resources` |
| 测试 | 创建、读取、引用校验、打包、删除、容量不足 |

## 6. HY-SD-SEC-IDENTITY-021 身份服务

| 项目 | 内容 |
|---|---|
| 服务定位 | 负责用户主体、会话上下文、账号状态和身份上下文。 |
| 非主责 | 权限裁决、业务数据、审计记录。 |
| 接口 | `CreateUser`、`DisableUser`、`GetCurrentIdentity`、`ListUsers`、`CreateSession`、`CloseSession` |
| 数据对象 | `UserAccount(userId, userName, status, roles)`、`IdentityPrincipal(principalId, displayName, source)`、`Session(sessionId, userId, createdAt, expiresAt)`、`IdentityContext(userId, sessionId, roles)` |
| 事件 | `UserCreated`、`UserDisabled`、`SessionCreated`、`SessionClosed`、`IdentityStateChanged` |
| 部署 | 进程名 `hy-service-security-identity`，数据目录 `/userdata/huayan/security/identity` |
| 测试 | 用户创建、禁用、会话创建、会话关闭、身份上下文读取 |

## 7. HY-SD-SEC-PERMISSION-022 权限服务

| 项目 | 内容 |
|---|---|
| 服务定位 | 负责权限点、角色策略、授权判断、策略版本和权限缓存。 |
| 非主责 | 用户主体管理、业务数据修改、审计记录存储。 |
| 接口 | `Authorize`、`BatchAuthorize`、`CreateRole`、`UpdateRolePolicy`、`ListPermissionPoints`、`GetPolicy` |
| 数据对象 | `PermissionPoint(name, resourceType, operation)`、`RolePolicy(roleId, permissions, version)`、`PermissionDecision(allowed, reason, policyVersion)`、`PermissionContext(actor, resource, operation)` |
| 事件 | `PermissionPolicyUpdated`、`PermissionDenied`、`RoleCreated` |
| 部署 | 进程名 `hy-service-security-permission`，数据目录 `/userdata/huayan/security/permission` |
| 测试 | 授权成功、授权失败、策略更新、缓存失效、角色变更、批量授权 |

## 8. HY-SD-DIAG-HEALTH-023 健康诊断服务

| 项目 | 内容 |
|---|---|
| 服务定位 | 负责服务健康状态、依赖状态、诊断事件、关键指标和故障摘要的统一收集与查询。 |
| 非主责 | 审计追溯、运行历史、业务主数据。 |
| 接口 | `ReportHealth`、`ReportDiagnosticEvent`、`GetServiceHealth`、`ListDiagnostics`、`GetDependencyGraph` |
| 数据对象 | `ServiceHealth(service, state, updatedAt)`、`DependencyHealth(service, dependency, state)`、`DiagnosticEvent(eventId, level, message, source)`、`HealthSnapshot(services, dependencies)` |
| 事件 | `ServiceHealthChanged`、`DependencyDegraded`、`DiagnosticEventRaised` |
| 部署 | 进程名 `hy-service-diagnostics-health`，数据目录 `/userdata/huayan/diagnostics` |
| 测试 | 健康上报、依赖降级、诊断事件、健康过期、查询 |

## 9. HY-SD-GOV-AUDIT-024 审计治理服务

| 项目 | 内容 |
|---|---|
| 服务定位 | 负责关键操作审计记录的接收、持久化、查询和导出。 |
| 非主责 | 普通日志、权限判断、业务主数据。 |
| 接口 | `AppendAuditRecord`、`BatchAppendAuditRecords`、`QueryAuditRecords`、`ExportAuditRecords` |
| 数据对象 | `AuditRecord(recordId, actor, action, target, result, occurredAt)`、`AuditActor(actorId, actorType)`、`AuditTarget(targetType, targetId)`、`AuditChangeSet(before, after)` |
| 事件 | `AuditRecordAppended`、`AuditAppendFailed`、`AuditExported` |
| 部署 | 进程名 `hy-service-governance-audit`，数据目录 `/userdata/huayan/audit` |
| 测试 | 审计写入、批量写入、查询、导出、重复记录、保留策略 |

## 10. HY-SD-GOV-VERSION-025 版本治理服务

| 项目 | 内容 |
|---|---|
| 服务定位 | 负责模型版本、资产版本、发布包版本、服务契约版本和兼容关系判断。 |
| 非主责 | 工程事实源、资产内容、发布包生成。 |
| 接口 | `RegisterVersion`、`CheckCompatibility`、`GetCompatibilityMatrix`、`GetMigrationAdvice`、`ListVersions` |
| 数据对象 | `VersionDescriptor(type, name, version)`、`CompatibilityRule(source, target, result)`、`CompatibilityResult(compatible, reason)`、`MigrationAdvice(from, to, actions)` |
| 事件 | `VersionRegistered`、`CompatibilityChanged`、`IncompatibleVersionDetected` |
| 部署 | 进程名 `hy-service-governance-version`，数据目录 `/userdata/huayan/version` |
| 测试 | 版本登记、兼容成功、不兼容阻断、迁移建议、矩阵查询 |

## 11. HY-SD-INT-ASSISTANT-026 智能辅助服务

| 项目 | 内容 |
|---|---|
| 服务定位 | 负责辅助建模、校验结果解释、资产推荐和诊断解释。 |
| 非主责 | 直接改变工程事实源、直接改变运行状态、绕过模型校验。 |
| 接口 | `SuggestModelFix`、`GenerateModelDraft`、`ExplainValidationResult`、`RecommendAssets`、`ExplainDiagnosticEvent` |
| 数据对象 | `AssistantRequest(requestId, context, prompt)`、`ModelDraftProposal(proposalId, changes)`、`ModelFixSuggestion(suggestionId, reason, patch)`、`DiagnosticExplanation(eventId, explanation)` |
| 事件 | `AssistantSuggestionGenerated`、`AssistantSuggestionAccepted`、`AssistantSuggestionRejected` |
| 部署 | 进程名 `hy-service-intelligence-assistant`，数据目录 `/userdata/huayan/intelligence/assistant` |
| 测试 | 建议生成、建议确认、建议拒绝、校验失败、输入脱敏 |

## 12. HY-SD-INT-ANALYSIS-027 智能分析服务

| 项目 | 内容 |
|---|---|
| 服务定位 | 负责历史数据分析、趋势分析、诊断摘要、分析任务管理和结果查询。 |
| 非主责 | 直接控制运行状态、修改工程模型、替代运行规则和告警服务。 |
| 接口 | `CreateAnalysisTask`、`GetAnalysisTask`、`QueryAnalysisResult`、`CancelAnalysisTask`、`ExplainTrend` |
| 数据对象 | `AnalysisTask(taskId, type, state, inputRef)`、`AnalysisInput(source, timeRange, filters)`、`AnalysisResult(taskId, result, generatedAt)`、`TrendExplanation(seriesId, summary)` |
| 事件 | `AnalysisTaskCreated`、`AnalysisTaskCompleted`、`AnalysisTaskFailed` |
| 部署 | 进程名 `hy-service-intelligence-analysis`，数据目录 `/userdata/huayan/intelligence/analysis` |
| 测试 | 任务创建、任务完成、任务失败、取消、数据缺失、结果查询 |

## 13. V1.0 不支持范围

1. 智能服务不直接写入工程事实源；
2. 支撑域服务不跨越业务主数据归属；
3. 历史存储后端采用统一抽象，不在服务设计中绑定具体数据库产品；
4. 分布式多主写入不进入 V1.0。

## 14. 修订记录

| 版本号 | 修订内容 | 日期 |
|---|---|---|
| V1.0 | 初次编写 | 2026-07-01 |
