# hy-service-adapter-rest 服务设计说明书

> Status: review-draft
> Service: `hy-service-adapter-rest`
> Category: `adapter`
> Language: 标准 C++20
> Last Updated: 2026-07-01

## 1. 服务定位

本服务负责 REST 类系统接入，把外部字段映射为 Huayan 运行状态，并把运行期动作请求转发为目标系统调用。本服务不是内部 API 网关，不管理工程模型，不保存运行历史。

## 2. 架构上下文

```text
REST system
↔ hy-service-adapter-rest
→ hy-service-runtime-state
hy-service-runtime-action
→ hy-service-adapter-rest
```

## 3. 职责

| 职责 | 说明 |
|---|---|
| 连接配置 | 管理目标系统连接参数。 |
| 请求调度 | 按接入映射执行周期性读取。 |
| 字段解析 | 将返回字段映射为内部状态值。 |
| 写入转发 | 将动作命令转换为目标系统请求。 |
| 诊断 | 上报调用失败、超时、字段缺失等问题。 |

## 4. 边界

接入映射归工程模型；实时状态归 `hy-service-runtime-state`；动作授权归 `hy-service-runtime-action` 和安全服务；长期历史归 `hy-service-storage-history`。

## 5. 方法与事件

方法：`OpenConnection`、`PollEndpoint`、`CallEndpoint`、`ExecuteRestWrite`、`GetConnectionState`。

事件：`AdapterConnected`、`AdapterDisconnected`、`RestCallSucceeded`、`RestCallFailed`、`AdapterDataChanged`。

## 6. 数据对象

`RestConnection`、`RestEndpointMapping`、`RestFieldMapping`、`AdapterWriteCommand`、`AdapterReadResult`。

## 7. 待评审问题

请求模板、响应解析表达式、失败重试策略和连接安全参数需接入规范细化。

## 8. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
