# hy-service-governance-version 服务设计说明书

> Status: review-draft
> Service: `hy-service-governance-version`
> Category: `governance`
> Language: 标准 C++20
> Last Updated: 2026-07-01

## 1. 服务定位

本服务负责模型版本、资产版本、发布包版本、服务契约版本和兼容关系判断。它不管理工程事实源，不生成发布包，不修改资产内容。

## 2. 架构上下文

```text
engineering-project / engineering-asset / engineering-package / runtime-engine
→ hy-service-governance-version
```

## 3. 职责

版本登记、版本兼容判断、迁移建议、兼容矩阵查询、版本变更事件发布。

## 4. 边界

模型内容归模型与资产体系；工程事实归 engineering-project；资产主数据归 engineering-asset；发布包归 engineering-package。

## 5. 方法与事件

方法：`RegisterVersion`、`CheckCompatibility`、`GetCompatibilityMatrix`、`GetMigrationAdvice`、`ListVersions`。

事件：`VersionRegistered`、`CompatibilityChanged`、`IncompatibleVersionDetected`。

## 6. 数据对象

`VersionDescriptor`、`CompatibilityRule`、`CompatibilityResult`、`MigrationAdvice`、`CompatibilityMatrix`。

## 7. 治理与诊断

支持语义版本、Schema 版本、契约版本和服务版本的兼容判断；不兼容必须显式返回原因。

## 8. 部署与实例策略

进程名 `hy-service-governance-version`。多实例需共享兼容规则存储。

## 9. 测试要求

覆盖版本登记、兼容成功、不兼容阻断、迁移建议、兼容矩阵查询。

## 10. 待评审问题

兼容规则表达方式、迁移工具接口、主版本升级策略需后续评审。

## 11. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
