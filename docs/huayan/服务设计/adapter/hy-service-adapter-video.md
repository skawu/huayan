# hy-service-adapter-video 服务设计说明书

> Status: review-draft
> Service: `hy-service-adapter-video`
> Category: `adapter`
> Language: 标准 C++20
> Last Updated: 2026-07-01

## 1. 服务定位

本服务负责图像通道接入状态、通道元数据、流地址映射、通道控制动作路由和诊断上报。

## 2. 架构上下文

```text
media source
↔ hy-service-adapter-video
→ hy-service-runtime-state
hy-service-runtime-action
→ hy-service-adapter-video
```

## 3. 职责

通道接入、状态映射、地址解析、动作路由、诊断上报。

## 4. 边界

显示渲染归 `hy-runtime`，历史文件归存储或外部平台，业务判断归 runtime-alarm/rule，动作授权归 runtime-action/security。

## 5. 方法与事件

方法：`OpenVideoConnection`、`ListVideoChannels`、`GetVideoChannelState`、`ResolveStreamRef`、`ExecuteVideoAction`。

事件：`VideoChannelOnline`、`VideoChannelOffline`、`VideoStreamChanged`、`VideoActionFailed`。

## 6. 数据对象

`VideoConnection`、`VideoChannelMapping`、`VideoStreamRef`、`VideoChannelState`、`VideoActionCommand`。

## 7. 待评审问题

具体协议和外部平台对接方式需要在接入规范中进一步确定。

## 8. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
