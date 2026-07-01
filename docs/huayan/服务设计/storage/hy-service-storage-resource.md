# hy-service-storage-resource 服务设计说明书

> Status: review-draft
> Service: `hy-service-storage-resource`
> Category: `storage`
> Language: 标准 C++20
> Last Updated: 2026-07-01

## 1. 服务定位

本服务负责工程资源文件、图标、图片、附件、导入导出文件、发布包相关文件引用的统一存储、校验和访问。它不解释工程语义，不管理工程资产主数据。

## 2. 架构上下文

```text
engineering-project / engineering-asset / engineering-package
→ hy-service-storage-resource
→ file system / object storage
```

## 3. 职责

资源上传、资源读取、资源引用校验、资源打包、资源清理、资源元数据管理。

## 4. 边界

工程模型归 `engineering-project`；工程资产语义归 `engineering-asset`；运行历史归 `storage-history`；资源文件内容不等于工程资产。

## 5. 方法与事件

方法：`CreateResourceRef`、`GetResource`、`CheckResourceRef`、`ExportResourceBundle`、`DeleteResourceRef`。

事件：`ResourceCreated`、`ResourceRefBroken`、`ResourceDeleted`、`ResourceStorageDegraded`。

## 6. 数据对象

`ResourceRef`、`ResourceMetadata`、`ResourceBundle`、`ResourceCheckResult`。

## 7. 治理与诊断

支持容量限制、文件类型策略、引用完整性检查、清理策略和存储健康检查。

## 8. 部署与实例策略

进程名 `hy-service-storage-resource`，默认数据目录 `/userdata/huayan/resources`。

## 9. 测试要求

覆盖资源创建、读取、引用校验、导出打包、删除引用、存储不可用和容量不足。

## 10. 待评审问题

对象存储选型、资源包格式、资源去重、资源签名和清理策略需后续评审。

## 11. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
