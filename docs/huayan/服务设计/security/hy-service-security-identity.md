# hy-service-security-identity 服务设计说明书

> Status: review-draft

本服务负责用户主体、会话上下文、账号状态等身份基础信息管理。权限策略由 `hy-service-security-permission` 管理，审计记录由 `hy-service-governance-audit` 管理。

## 架构上下文

```text
hy-designer / hy-runtime
→ hy-service-security-identity
→ hy-service-security-permission
```

## 职责

- 用户主体管理
- 会话上下文管理
- 状态查询
- 身份事件上报

## 方法

- `CreateUser`
- `DisableUser`
- `GetCurrentIdentity`
- `ListUsers`
- `CreateSession`
- `CloseSession`

## 数据对象

- `UserAccount`
- `IdentityPrincipal`
- `Session`
- `IdentityContext`

## 待评审问题

- 初始用户如何创建
- 会话存储方式
- 离线部署下的身份初始化策略

## 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
