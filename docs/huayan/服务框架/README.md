# Huayan 后台服务框架规范

> Status: review-draft

## 1. 文档定位

本目录定义 `hy-service-*` 后台微服务的统一工程结构、启动入口、配置加载、日志、错误处理、健康检查、服务间调用、存储抽象和测试规范。

## 2. 标准工程结构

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

## 3. 服务启动规范

每个服务包含配置加载、日志初始化、依赖初始化、生命周期状态机、健康检查入口和优雅停止处理。

## 4. 通用运行状态

```text
NotStarted → Starting → Initializing → Ready → Running
                                      ↘ Degraded
Stopping → Stopped
Failed
Maintenance
```

## 5. 通用抽象

| 抽象 | 说明 |
|---|---|
| `ServiceApplication` | 服务进程入口和生命周期管理 |
| `ServiceConfig` | 服务配置对象 |
| `ConfigLoader` | 配置加载器 |
| `HealthReporter` | 健康状态上报 |
| `DiagnosticsReporter` | 诊断事件上报 |
| `Result<T>` | 统一返回对象 |
| `ErrorCode` | 统一错误码 |
| `Repository` | 数据访问抽象 |
| `DependencyClient` | 下游服务客户端抽象 |

## 6. 实现规则

1. 遵守服务设计文档；
2. 不扩大服务边界；
3. 后台服务不依赖 Qt；
4. mock 只用于测试或过渡；
5. 字段级契约以接口与契约文档为准；
6. 未定义内容标注 TODO；
7. 提供单元测试和 README。
