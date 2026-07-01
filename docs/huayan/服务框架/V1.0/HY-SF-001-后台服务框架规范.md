# 后台服务框架规范

> 文档编码：HY-SF-001  
> 文档名称：后台服务框架规范  
> 版本号：V1.0  
> 修订内容：初次编写  
> 状态：正式发布  
> 适用范围：Huayan 后台微服务工程实现  
> 更新日期：2026-07-01

## 1. 文档目的

本文档定义 Huayan 后台服务统一工程结构、启动入口、生命周期、配置、日志、错误处理、健康检查、依赖访问、存储抽象和测试规范。

## 2. 工程结构

```text
services/{service-name}/
├── CMakeLists.txt
├── README.md
├── include/
├── src/
│   ├── main.cpp
│   ├── application/
│   ├── domain/
│   ├── infrastructure/
│   ├── interfaces/
│   └── config/
└── tests/
```

## 3. 统一运行状态

| 状态 | 说明 |
|---|---|
| `NotStarted` | 服务未启动。 |
| `Starting` | 服务启动中。 |
| `Initializing` | 配置、依赖和存储初始化中。 |
| `Ready` | 已就绪，可接受请求。 |
| `Running` | 正常运行。 |
| `Degraded` | 依赖部分异常，服务部分能力可用。 |
| `Stopping` | 正在停止。 |
| `Stopped` | 已停止。 |
| `Failed` | 不可恢复错误。 |
| `Maintenance` | 维护状态。 |

## 4. 通用抽象

| 抽象 | 说明 |
|---|---|
| `ServiceApplication` | 服务进程入口和生命周期管理。 |
| `ServiceConfig` | 服务配置对象。 |
| `ConfigLoader` | 配置加载器。 |
| `HealthReporter` | 健康状态上报。 |
| `DiagnosticsReporter` | 诊断事件上报。 |
| `Result<T>` | 统一返回对象。 |
| `ErrorCode` | 统一错误码。 |
| `Repository` | 本服务私有数据访问抽象。 |
| `DependencyClient` | 下游服务客户端抽象。 |

## 5. 错误处理

业务方法统一返回 `Result<T>`。错误对象包含 `code`、`category`、`message`、`details`、`requestId` 和 `operationId`。服务不得向调用方暴露未分类异常。

## 6. 日志与诊断

日志必须结构化，字段包括 `time`、`level`、`service`、`operationId`、`requestId`、`message`、`errorCode`。敏感内容不得进入普通日志。

## 7. 健康检查

每个服务必须提供 liveness、readiness、dependency health 和 storage health。健康结果统一包含 `service`、`state`、`dependencies`、`updatedAt`。

## 8. Repository 规范

服务拥有的数据必须通过 Repository 抽象访问。其它服务不得直接访问该服务私有存储，必须通过服务接口访问。

## 9. Coding Agent 实现约束

1. 必须遵守服务设计说明书和接口契约；
2. 不得扩大服务边界；
3. 后台服务不得依赖 Qt；
4. Mock 只能用于测试或过渡；
5. 字段级契约以 V1.0 接口与数据契约规范为准；
6. 每个服务必须提供单元测试和 README。

## 10. V1.0 不支持范围

1. 后台服务不提供图形界面能力；
2. 服务框架不绑定具体容器编排产品；
3. 服务框架不提供动态插件执行能力。

## 11. 修订记录

| 版本号 | 修订内容 | 日期 |
|---|---|---|
| V1.0 | 初次编写 | 2026-07-01 |
