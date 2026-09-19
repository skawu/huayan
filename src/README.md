# Source tree

src 只承载可复用的 Huayan 标准 C++ 平台能力，不拥有独立产品进程身份。目标边界以 [ADR-HY-006](../docs/zh-CN/04-系统架构/ADR/ADR-HY-006-源码目录与进程边界.md) 为准。

## 目标依赖层

- foundation：最低层通用基础。
- domain：领域模型与不变量，只依赖 foundation。
- application：用例、端口、命令、查询与流程协调。
- runtime：运行实例、调度、执行上下文和状态。
- gateways、protocols、storage：接入、协议和存储抽象。
- infrastructure、adapters：外部实现与边界转换。

依赖只允许由外向内。services 可以依赖 src，src 不得依赖 services；apps 通过应用端口或公开契约使用核心能力。

## Qt 边界

Qt 代码只允许位于 apps 或名称与职责明确的 Qt Adapter。src/application、src/domain、后台服务和其他内层不得链接 Qt、包含 Qt 头文件或暴露 Qt 类型。技术基线见 [ADR-HY-005](../docs/zh-CN/04-系统架构/ADR/ADR-HY-005-C++20与Qt技术基线.md)。

## 迁移目录

- src/common：transition，拆分为标准 C++ 基础能力和 Qt Adapter。
- src/contracts：transition，按所有权迁移到领域、应用或 schemas。
- src/iec61499：transition-specialized，保留专项语义并移除内层 Qt 耦合。
- src/platform、src/model 等目录逐项确认稳定层或目标迁移层。

迁移目录不是新代码的架构模板。移动实现前必须先建立稳定端口和回归测试。

## 目标态占位目录（`#2745` P1-8；登记于 2026-09-19）

以下 **18 个目录**当前仅含占位文件（`.gitkeep`）、**未进入构建图**（无 `CMakeLists.txt`、无目标引用）。
复核依据：`ADR-HY-006` 对 `adapters` / `messaging` / `model` 三个族均有**族级**能力提及；
其中 `src/adapters/{modbus,opcua}` 另有 `TD01-WBS01` 能力族 `adapter.modbus/mqtt/opcua` 明文依据。
据此判定为 **目标态占位（planned），非残留** ⇒ **保留**；删除须 Human 对精确清单明确批准。

| 目录 | 目标态定位 | 实现现状 |
|---|---|---|
| `src/adapters/can` | 场总线适配器（进程内适配层） | 占位 |
| `src/adapters/modbus` | 同上；`TD01-WBS01` 明文能力族 | 占位 |
| `src/adapters/opcua` | 同上；`TD01-WBS01` 明文能力族 | 占位 |
| `src/adapters/rest` | HTTP/REST 适配器 | 占位 |
| `src/adapters/static-sparkplug` | 静态 Sparkplug 载荷适配器 | 占位 |
| `src/adapters/video-platform` | 视频平台适配器 | 占位 |
| `src/messaging/bus/embedded` · `bus/remote` | 消息总线（嵌入式 / 远端通道） | 占位 |
| `src/messaging/mqtt/{broker,client,session}` | MQTT 代理 / 客户端 / 会话 | 占位 |
| `src/messaging/sparkplug/{codec,lifecycle,mapping,payload,topic}` | Sparkplug 编解码 / 生命周期 / 映射 / 载荷 / 主题 | 占位 |
| `src/model/project-model/{api,engine,model,package}` | 项目模型对外 API / 引擎 / 模型 / 打包 | 占位 |

### 与相邻层的消歧（`adapters` 同名两层，**双方均保留**）

- `src/adapters/*` = **进程内适配器实现层**，由 `src/adapters/CMakeLists.txt` 的 `hy_adapters` 目标承载；
- `src/gateways/adapters/*` = **网关侧骨架**（面向 `huayan::Gateway::HyProtocolMessage`）——
  其 `can` / `modbus` / `opcua` 三个 README 已由迁移台账登记为 **`retain`（原位保留）**，
  `mqtt/` 含真实实现 `HyMqttAdapter.{h,cpp}`（被 `tests/gateways/gateway_mqtt_flow_test.cpp` 引用）。

**权威实现层尚未裁定**（`#2745` P1-8 ②）：裁定前**不得删除任一侧、不得新增实现**。
本表为**现状登记**，不构成实现授权；新增实现前请先确认权威实现层与目标态定位。
