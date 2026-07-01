# hy-service-governance-audit 服务设计说明书

> Status: review-draft
> Service: `hy-service-governance-audit`
> Category: `governance`
> Language: 标准 C++20
> Last Updated: 2026-07-01

## 1. 服务定位

本服务负责关键操作审计记录的接收、持久化、查询和导出。它不代替普通日志，不裁决权限，不管理业务主数据。

## 2. 架构上下文

```text
hy-service-* / hy-designer / hy-runtime
→ hy-service-governance-audit
→ audit query / export
```

## 3. 职责

审计记录写入、审计查询、审计导出、审计保留策略、写入失败补偿接收。

## 4. 边界

普通日志归服务框架；权限判断归 `security-permission`；运行历史归 `storage-history`；诊断事件归 `diagnostics-health`。

## 5. 方法与事件

方法：`AppendAuditRecord`、`BatchAppendAuditRecords`、`QueryAuditRecords`、`ExportAuditRecords`。

事件：`AuditRecordAppended`、`AuditAppendFailed`、`AuditExported`。

## 6. 数据对象

`AuditRecord`、`AuditActor`、`AuditTarget`、`AuditChangeSet`、`AuditQueryResult`。

## 7. 治理与诊断

支持查询分页、保留周期、导出控制和写入失败补偿。

## 8. 部署与实例策略

进程名 `hy-service-governance-audit`。多实例需保证审计记录唯一 ID。

## 9. 测试要求

覆盖审计写入、批量写入、查询、导出、写入失败、重复记录、保留策略。

## 10. 待评审问题

审计存储后端、审计导出格式和保留周期需后续评审。

## 11. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
