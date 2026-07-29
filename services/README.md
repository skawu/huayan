# Services

本目录只承载 Huayan 后台可部署进程的入口、配置、公开 API Adapter、健康检查和生命周期装配。可复用业务逻辑属于 src，用户应用属于 apps。

目标部署单元与成熟度的唯一人工事实源为 [ADR-HY-007](../docs/zh-CN/04-系统架构/ADR/ADR-HY-007-服务能力与成熟度目录.md)；services/CMakeLists.txt 只证明目标已进入构建，不证明已经实现或可交付。

## 目标部署单元（13 个）

### 工程域

- hy-service-engineering-project：工程模型服务
- hy-service-engineering-asset：工程资产服务
- hy-service-engineering-package：发布包服务
- hy-service-engineering-deployment：部署编排服务
- hy-service-engineering-release：发布服务

### 治理域

- hy-service-governance-version：版本治理服务

### 运行域

- hy-service-runtime-engine：运行引擎服务，内部承载 state、rule、action 能力
- hy-service-runtime-binding：运行绑定服务
- hy-service-runtime-monitor：运行监测服务，内部承载 alarm、trend 和诊断能力

### 适配域

- hy-service-adapter-modbus：Modbus 适配服务
- hy-service-adapter-mqtt：MQTT 适配服务
- hy-service-adapter-opcua：OPC UA 适配服务

### 存储域

- hy-service-storage-history：历史存储服务

## 边界规则

- services 可以依赖 src，src 不得依赖 services。
- 服务目录不得实现产品 UI，也不得把可复用业务逻辑留在进程入口层。
- state、rule、action、alarm、trend 当前不是目标独立进程。
- security、audit、resource、CAN、REST、video、simulation、intelligence 等在通过独立部署价值 ADR 前，只能登记为能力或候选服务。
- 旧式 hy-*-service 命名内容属于 legacy，不得作为新服务模板。

## 实现状态

build-integrated、skeleton、partial、runnable、verified、deliverable 必须分开记录。没有测试和交付证据，不得仅因目录或 CMake 目标存在而声明服务已实现。

## 相关事实源

- [ADR-HY-005：技术基线](../docs/zh-CN/04-系统架构/ADR/ADR-HY-005-C++20与Qt技术基线.md)
- [ADR-HY-006：源码与进程边界](../docs/zh-CN/04-系统架构/ADR/ADR-HY-006-源码目录与进程边界.md)
- [ADR-HY-007：服务目录](../docs/zh-CN/04-系统架构/ADR/ADR-HY-007-服务能力与成熟度目录.md)
- services/CMakeLists.txt
