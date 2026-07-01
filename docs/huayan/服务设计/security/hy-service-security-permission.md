# hy-service-security-permission 服务设计说明书

> Status: review-draft
> Service: `hy-service-security-permission`
> Category: `security`
> Language: 标准 C++20
> Last Updated: 2026-07-01

## 1. 服务定位

本服务负责权限点、角色策略、授权判断和策略变更。它不管理用户主体基础信息，不直接修改业务数据。

## 2. 架构上下文

```text
业务服务 / hy-designer / hy-runtime
→ hy-service-security-permission
→ hy-service-governance-audit
```

## 3. 职责

权限点管理、角色策略管理、授权判断、权限缓存、策略变更审计。

## 4. 边界

用户主体归 `security-identity`；业务数据归各业务服务；审计记录归 `governance-audit`。

## 5. 方法与事件

方法：`Authorize`、`BatchAuthorize`、`CreateRole`、`UpdateRolePolicy`、`ListPermissionPoints`、`GetPolicy`。

事件：`PermissionPolicyUpdated`、`PermissionDenied`、`RoleCreated`。

## 6. 数据对象

`PermissionPoint`、`RolePolicy`、`PermissionDecision`、`PermissionContext`。

## 7. 治理与诊断

支持权限缓存失效、策略版本、权限点命名规范和拒绝原因诊断。

## 8. 测试要求

覆盖授权成功、授权失败、策略更新、缓存失效、角色变更和批量授权。

## 9. 待评审问题

权限模型粒度、对象级权限、离线部署默认策略和权限缓存策略需后续评审。

## 10. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
