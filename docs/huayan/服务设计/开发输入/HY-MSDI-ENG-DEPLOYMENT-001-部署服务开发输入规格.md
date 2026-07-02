---
Status: canonical
Language: CN
Maintainer: Huayan Project Team
Last updated: 2026-07-02
---

# 部署服务开发输入规格

> 文档编码：HY-MSDI-ENG-DEPLOYMENT-001  
> 文档名称：部署服务开发输入规格  
> 状态：正式发布  
> 适用范围：`hy-service-engineering-deployment` 代码开发输入

## 1. 服务定位

`hy-service-engineering-deployment` 负责部署配置、部署计划、部署执行记录和回滚记录。该服务不生成运行发布包，不解释运行模型，不执行运行态业务逻辑。

## 2. 服务边界

| 项目 | 内容 |
|---|---|
| 主责 | 部署配置管理、部署计划生成、部署前检查、部署记录、回滚记录。 |
| 非主责 | 发布包生成、运行状态管理、运行模型解释、现场协议接入。 |
| 调用方 | `hy-designer`、运维工具。 |
| 依赖方 | `hy-service-engineering-package`、`hy-service-diagnostics-health`、`hy-service-governance-audit`、`hy-service-security-permission`。 |

## 3. 数据模型

| 对象 | 字段 |
|---|---|
| `DeploymentProfile` | `profileId`、`profileName`、`targetNodes`、`serviceInstances`、`runtimePackagePolicy`、`createdBy`、`createdAt`、`updatedAt`。 |
| `DeploymentPlan` | `planId`、`packageId`、`profileId`、`steps`、`preChecks`、`rollbackPlan`、`createdBy`、`createdAt`。 |
| `DeploymentRecord` | `recordId`、`planId`、`packageId`、`status`、`startedAt`、`finishedAt`、`operator`、`logs`。 |
| `RollbackRecord` | `rollbackId`、`recordId`、`fromPackageId`、`toPackageId`、`status`、`operator`、`createdAt`。 |

## 4. 接口契约

| 方法 | 请求对象 | 响应对象 | 权限点 | 审计 |
|---|---|---|---|---:|
| `CreateDeploymentProfile` | `CreateDeploymentProfileRequest` | `DeploymentProfile` | `engineering.deployment.profile.create` | 是 |
| `UpdateDeploymentProfile` | `UpdateDeploymentProfileRequest` | `DeploymentProfile` | `engineering.deployment.profile.update` | 是 |
| `GetDeploymentProfile` | `GetDeploymentProfileRequest` | `DeploymentProfile` | `engineering.deployment.profile.read` | 否 |
| `ListDeploymentProfiles` | `ListDeploymentProfilesRequest` | `DeploymentProfileListResult` | `engineering.deployment.profile.read` | 否 |
| `CreateDeploymentPlan` | `CreateDeploymentPlanRequest` | `DeploymentPlan` | `engineering.deployment.plan.create` | 是 |
| `ValidateDeploymentPlan` | `ValidateDeploymentPlanRequest` | `DeploymentPlanValidationResult` | `engineering.deployment.plan.validate` | 否 |
| `ExecuteDeployment` | `ExecuteDeploymentRequest` | `DeploymentRecord` | `engineering.deployment.execute` | 是 |
| `GetDeploymentRecord` | `GetDeploymentRecordRequest` | `DeploymentRecord` | `engineering.deployment.record.read` | 否 |
| `RollbackDeployment` | `RollbackDeploymentRequest` | `RollbackRecord` | `engineering.deployment.rollback` | 是 |

## 5. 事件契约

| 事件 | 触发条件 |
|---|---|
| `DeploymentProfileCreated` | 创建部署配置成功。 |
| `DeploymentPlanCreated` | 创建部署计划成功。 |
| `DeploymentStarted` | 部署开始。 |
| `DeploymentSucceeded` | 部署成功。 |
| `DeploymentFailed` | 部署失败。 |
| `DeploymentRolledBack` | 回滚完成。 |

## 6. 错误码

| 错误码 | 说明 |
|---|---|
| `DEPLOYMENT_PARAM_ERROR` | 参数非法。 |
| `DEPLOYMENT_PROFILE_NOT_FOUND` | 部署配置不存在。 |
| `DEPLOYMENT_PACKAGE_NOT_FOUND` | 发布包不存在。 |
| `DEPLOYMENT_TARGET_UNAVAILABLE` | 目标节点不可用。 |
| `DEPLOYMENT_PRECHECK_FAILED` | 部署前检查失败。 |
| `DEPLOYMENT_EXECUTION_FAILED` | 部署执行失败。 |
| `DEPLOYMENT_ROLLBACK_FAILED` | 回滚失败。 |

## 7. 配置契约

| 配置项 | 类型 | 默认值 | 说明 |
|---|---|---|---|
| `serviceName` | string | `hy-service-engineering-deployment` | 服务名称。 |
| `deploymentRoot` | string | `/userdata/huayan/deployment` | 部署数据目录。 |
| `recordRetentionDays` | int | `180` | 部署记录保留天数。 |
| `enablePreCheck` | bool | `true` | 启用部署前检查。 |
| `logLevel` | string | `info` | 日志级别。 |

## 8. 存储结构

```text
/userdata/huayan/deployment/
├── profiles/
├── plans/
├── records/
└── rollback/
```

## 9. 测试验收

1. 创建部署配置后可读取；
2. 部署计划能关联发布包；
3. 部署计划校验能识别目标节点缺失；
4. 部署执行可记录状态；
5. 部署失败可生成失败记录；
6. 回滚可生成回滚记录；
7. 服务重启后部署记录可查询。
