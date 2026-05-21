# Runtime Embedded Backend Service 边界最小整理（V0.1）

> Status: draft-for-review
> Issue: #414
> Based on: #410 architecture baseline

## 1. 目标

本文固化 V0.1 Runtime 的最小边界：Runtime 仍采用 single-process embedded backend 方式运行，但代码职责必须按 Runtime Frontend 与 Runtime Backend Services 分层理解。

V0.1 不做真实进程拆分、不做 K3S、不做容器部署、不做完整 MQTT Broker 集成。本文只约束当前单进程内的职责边界，避免 QML 或 UI 层直接承载协议访问、业务执行和设备控制。

## 2. V0.1 运行形态

```text
HyRuntime executable
├─ Runtime Frontend
│  └─ QML app / windows / scene / components
└─ Embedded Backend Services
   ├─ TagService
   ├─ RuntimeDataBridge
   ├─ BindingEngine
   ├─ ActionExecutor
   ├─ FlowRuntime
   └─ ProtocolAdapter implementations
```

该形态是 V0.1 的兼容实现，不代表目标架构仍是单体 Runtime。后续 frontend / backend 分离应基于 ProjectDocument、DeploymentProfile 和受控服务接口演进。

## 3. Runtime Frontend 边界

Runtime Frontend 指 `runtime/qml/` 下的 QML 应用、窗口、场景和组件。

允许职责：

- 渲染工程页面和组件。
- 展示 tag value、quality、告警、诊断和运行状态。
- 接收用户交互。
- 通过注入的受控对象读取数据或触发动作。
- 展示 action ack、失败原因或 stale/offline 状态。

禁止职责：

- 不直接访问 Modbus、MQTT、串口、Socket 或现场设备。
- 不直接持有协议连接。
- 不直接执行业务控制规则。
- 不绕过 RuntimeDataBridge / ActionExecutor 写入运行状态。
- 不把 stale/bad/offline 值当作可直接控制设备的输入。

## 4. Embedded Backend Services 边界

Embedded Backend Services 指 V0.1 单进程内由 C++ 创建和持有的运行服务。

| 服务 | V0.1 职责 |
|---|---|
| TagService | 维护 tag 当前值、quality 和基础类型 |
| RuntimeDataBridge | 向 Frontend 提供受控数据读取、快照和更新信号 |
| BindingEngine | 根据 ProjectDocument binding 将 tag 映射到 UI property |
| ActionExecutor | 接收 Frontend action 请求，校验后执行受控动作 |
| FlowRuntime | 串联 DataFlow / EventFlow 最小运行链 |
| ProtocolAdapter | 只在 backend 边界内访问外部协议或模拟协议 |

Backend Services 可以在 V0.1 与 Frontend 同进程运行，但其职责仍属于 backend。后续拆分时，应优先复用这些服务边界，而不是把业务逻辑迁回 QML。

## 5. 当前代码映射

`runtime/src/main.cpp` 当前负责 V0.1 embedded backend 装配：

- 创建 `ITagService` 实例，优先加载工程 tag 或显式 tag backend。
- 创建 `RuntimeDataBridge` 并连接 tag 服务。
- 创建 `BindingEngine` 并设置 `RuntimeDataBridge`。
- 创建 `ActionExecutor` 并设置 `RuntimeDataBridge`。
- 创建 `FlowRuntime` 并初始化 DataFlow / EventFlow 调度。
- 将 `tagManager`、`runtimeDataBridge`、`bindingEngine`、`actionExecutor`、`flowRuntime` 注入 QML context。

QML 可以使用这些注入对象完成 HMI 展示和受控交互，但不得新增协议访问对象或设备直连路径。

## 6. 受控接口规则

| Frontend 需求 | 允许路径 | 禁止路径 |
|---|---|---|
| 读取 tag value | QML -> RuntimeDataBridge / TagService 只读接口 | QML -> ProtocolAdapter / device |
| 刷新 UI property | RuntimeDataBridge -> BindingEngine -> QML property | QML 自行轮询外部协议 |
| 触发 action | QML event -> ActionExecutor -> backend service | QML 直接写设备或协议 |
| 查看诊断 | Backend diagnostic/log -> Frontend display | Frontend 自行判断服务健康 |
| 协议数据接入 | ProtocolAdapter -> TagService / RuntimeDataBridge | QML 直连 Modbus/MQTT/Socket |

## 7. V0.1 不做范围

- 不做真实 frontend / backend 进程拆分。
- 不引入 Docker、K3S 或容器编排。
- 不实现完整 MQTT Broker 集成。
- 不新增 Designer UI。
- 不改变 ProjectDocument schema。
- 不修改项目开发规范、AGENTS、AI Project OS 或 worker 协作规则语义。

## 8. 最小验证路径

#414 的最小验证应覆盖：

1. 文档静态检查：`git diff --check`。
2. 编码检查：`python tools/ai-governance/check_text_encoding.py`。
3. QML 直连协议检查：确认 `runtime/qml/` 未新增 Modbus、MQTT、Socket、serial 等协议访问。
4. Runtime 构建或启动验证：在本地构建环境可用时执行 `tools/product/Invoke-V1Build.ps1` 或 Runtime smoke。

如果构建被既有环境或依赖问题阻断，PR 必须如实记录阻断点，不得把未执行项写成通过。

## 9. 结论

V0.1 Runtime 的正确实现口径是：single-process embedded backend 最小闭环。Frontend 负责 HMI 展示和交互，Backend Services 负责 tag、binding、action、protocol 和诊断等业务运行能力。即使二者暂时同进程，也必须保持职责边界清晰。
