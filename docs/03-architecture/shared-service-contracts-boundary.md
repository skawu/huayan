# Huayan shared Service Contracts 边界试点

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-16
> Issue: #714, #692, #687

## 1. 目标

本文记录 `shared/core/services` 第一阶段审计结果，明确 service contracts、runtime implementation、factory / bridge、protocol adapter 的边界，并为后续少量接口迁移提供试点顺序。

本阶段只建立分类清单和迁移规则，不直接移动 C++ 文件，不修改 include 路径，不修改 `shared/CMakeLists.txt`。

## 2. 当前结论

`shared/core/services` 当前不是单一职责目录，而是混合了以下内容：

| 类别 | 当前文件 | 当前判断 | 目标归属 |
|---|---|---|---|
| Service contracts | `itagservice.h/.cpp` | QObject 接口 + 少量默认实现 | `core/services/contracts/` |
| Service contracts | `ibindingengine.h` | 纯接口 | `core/services/contracts/` |
| Service contracts | `iactionexecutor.h` | 纯接口 | `core/services/contracts/` |
| Service contracts | `ialarmservice.h` | 接口 + 告警轻量模型 | `core/services/contracts/`，模型后续可拆 `core/domain/alarm/` |
| Service contracts | `ihistoryservice.h` | 接口 + 趋势/历史轻量模型 | `core/services/contracts/`，模型后续可拆 `core/domain/history/` |
| Placeholder contract | `iauthservice.h` | 仅空接口 | 暂留，后续结合权限模型重审 |
| Runtime implementation | `mocktagservice.*` | Mock / test / demo 实现 | `core/runtime/embedded/` 或 `services/runtime-backend/embedded/` |
| Runtime implementation | `statictagservice.*` | 静态 / demo 实现 | `core/runtime/embedded/` 或 `services/runtime-backend/embedded/` |
| Runtime implementation | `impl/bindingengine.*` | Runtime 绑定实现 | `core/runtime/embedded/` |
| Runtime implementation | `impl/actionexecutor.*` | Runtime 动作实现 | `core/runtime/embedded/` |
| Runtime implementation | `impl/alarmservice.*` | Runtime 告警实现 | `core/runtime/embedded/` |
| Runtime implementation | `impl/memorytrendservice.*` | Runtime 趋势/历史内存实现 | `core/runtime/embedded/` |
| Runtime flow | `impl/flowruntime.*` | Runtime 流程执行 | `core/runtime/embedded/` |
| Factory / bridge | `tagservicefactory.*` | 工厂与默认装配 | `core/runtime/bootstrap/` |
| Factory / bridge | `runtimedatabridge.*` | Runtime 数据桥 | `core/runtime/bridge/` |
| Data source manager | `datasourcemanager.*` | 数据源编排 | `adapters/datasource/` 或 `core/runtime/datasource/` |
| Protocol adapter contract | `iprotocoladapter.*` | 协议接口 + 配置模型 + 注册表 | 拆分到 `adapters/protocol/contracts/`、`core/domain/protocol/`、`adapters/protocol/registry/` |
| Protocol adapter implementation | `impl/modbusadapter.*` | Modbus 实现 | `adapters/protocol/modbus/` |
| Protocol adapter implementation | `impl/mockprotocoladapter.*` | Mock 协议实现 | `adapters/protocol/mock/` |

## 3. 边界规则

### 3.1 contracts 的允许内容

Service contracts 目录只允许保存：

1. 抽象接口；
2. 必要的 Qt 信号 / 槽 / Q_INVOKABLE 声明；
3. 与接口不可分离的轻量值对象；
4. 最少量默认行为，例如 QObject 构造、析构或兼容默认方法。

### 3.2 contracts 的禁止内容

Service contracts 目录不得保存：

1. 具体协议实现；
2. 具体存储实现；
3. Runtime 装配逻辑；
4. mock / static / demo 实现；
5. 设备协议配置细节大对象；
6. 对数据库、MQTT、Modbus、OPC UA 等外部依赖的直接绑定。

### 3.3 adapter 边界

`IProtocolAdapter` 当前同时承载接口、Modbus/MQTT 配置结构和注册表，不适合作为纯 service contract 直接迁移。

后续应拆为：

```text
adapters/protocol/contracts/IProtocolAdapter.h
core/domain/protocol/ProtocolConfigModels.h
adapters/protocol/registry/ProtocolAdapterRegistry.h
```

## 4. 建议迁移顺序

### 4.1 第一批：纯接口候选

优先迁移风险最低的纯接口：

1. `ibindingengine.h`
2. `iactionexecutor.h`
3. `iauthservice.h`

建议方式：

- 新建目标路径；
- 保留旧路径转发头文件；
- `shared/CMakeLists.txt` 同步包含新文件和旧兼容头；
- Runtime / Designer 不改业务逻辑；
- 本地构建通过后再考虑删除旧 include。

### 4.2 第二批：接口 + 少量默认实现

第二批处理：

1. `itagservice.h/.cpp`
2. `ialarmservice.h`
3. `ihistoryservice.h`

注意事项：

- `itagservice.cpp` 包含默认兼容实现，迁移时必须更新 CMake 源文件。
- `ialarmservice.h` 和 `ihistoryservice.h` 含轻量数据模型，后续可拆分 domain model，但不建议在第一批同时拆。

### 4.3 第三批：implementation 与 bootstrap

第三批处理：

```text
mocktagservice.*
statictagservice.*
tagservicefactory.*
runtimedatabridge.*
impl/bindingengine.*
impl/actionexecutor.*
impl/alarmservice.*
impl/memorytrendservice.*
impl/flowruntime.*
```

这些文件不属于 contracts，应进入 runtime embedded / bootstrap / bridge 方向。

### 4.4 第四批：protocol adapter

最后处理协议适配器相关文件：

```text
iprotocoladapter.*
impl/modbusadapter.*
impl/mockprotocoladapter.*
datasourcemanager.*
```

该批涉及 adapter、domain model、registry 和外部依赖边界，必须单独 Issue / PR。

## 5. 后续 PR 建议

1. PR-A：新增 `core/services/contracts/` 目录并迁移 `IBindingEngine` / `IActionExecutor` / `IAuthService`，保留兼容头。
2. PR-B：迁移 `ITagService`，同步 CMake 与 include 兼容。
3. PR-C：迁移 `IAlarmService` / `IHistoryService`，暂不拆 domain model。
4. PR-D：迁移 mock/static/tag factory/runtime data bridge 到 runtime embedded / bootstrap / bridge。
5. PR-E：拆 `IProtocolAdapter`，建立 protocol adapter 目标边界。

## 6. 验证要求

迁移 C++ 文件时必须执行：

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
python tools/validation/validate_v0_1.py --build-dir build
```

只改文档时至少执行：

```bash
python tools/ai-governance/check_text_encoding.py
```

## 7. 本轮不做范围

- 不移动 C++ 文件。
- 不修改 include 路径。
- 不修改 `shared/CMakeLists.txt`。
- 不拆 `IProtocolAdapter`。
- 不删除旧路径。
- 不改变 Runtime / Designer 构建入口。
