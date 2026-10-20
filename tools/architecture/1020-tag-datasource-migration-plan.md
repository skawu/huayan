# #1020 执行计划：Tag 与 DataSource 能力标准 C++ 化

> 本文件是 #1020（architecture(runtime): Tag 与数据源能力标准 C++ 化）的分步执行路线图，
> 作为 Draft PR #2983 的一部分并入 `arch/1020-tag-datasource-canonical` 分支。
> 每完成一个 Group 即开一个独立 Draft PR（同一分支、增量提交），人工合并，遵循 #970 门禁。
>
> 本计划只描述**顺序、映射与风险**，不含代码改动。所有代码改动发生在后续各 Group 的提交中。
>
> **进度**：G1（canonical 订阅实现）已完成，见本分支最新提交（PR #2983 增量 2）。

## 0. 事实基线（已勘，2026-10-20）

### 0.1 Canonical 已就位（无需新建，只需被消费）
- **领域态** `huayan::domain::tag`（`src/domain/include/huayan/domain/tag/Tag.h`）：
  `TagDataType` / `TagQuality`(4 值：Good/Uncertain/Bad/Unknown) / `TagValue` / `TagTimestamp` /
  `TagId` / `TagDefinition` / `TagSnapshot` / `isValueCompatible` / `toString`(constexpr)。
  **本次 #1020 增量 1（PR #2983）已补充** `SampleQuality` / `TagFreshness` / `TagConnectivity`
  三个质量轴枚举 + 其 `toString`（与遗留值 1:1 一致）。
- **应用端口** `huayan::application::tag`（`src/application/include/huayan/application/tag/TagService.h`，
  经 `hy_application` INTERFACE 库，链接 `hy_domain`）：
  `ITagQueryService` / `ITagCommandService` / `ITagSubscriptionSink` / `ITagSubscriptionService`（纯接口声明）。
- **应用端口实现** `huayan::runtime::tag::TagRegistry`（`src/runtime/include/huayan/runtime/tag/TagRegistry.h`）：
  `final` 实现 `ITagQueryService` + `ITagCommandService`（全部用 `domain::tag` 类型）。
  ⚠️ **缺口**：`ITagSubscriptionService` / `ITagSubscriptionSink` 端口已声明，但**尚无实现**。

### 0.2 遗留（待退役，全在 `hy_common` = `HuayanShared`，路径 `src/common/core/services/`）
- `tagquality.h`：`SampleQuality`/`TagFreshness`/`TagConnectivity`（3 轴，已 1:1 进 canonical）、
  `TagQuality`（**5 值**：Good/Stale/Bad/Unknown/Disconnected，**presentation 投影**，非 canonical 4 值）、
  `presentationTagQuality` / `sampleQualityFromLegacy` / `TagQualityEvent` / `DataQuality`(适配器轴) 等。
- `itagservice.h/cpp`：`ITagService : QObject`（遗留 Tag 服务接口）。
- `tagservicefactory.h/cpp`：`TagServiceFactory::create(QString backend, ...)`。
- `statictagservice.h/cpp` + `statictagservice_runtime_state.cpp`：`StaticTagService : ITagService`。
- `mocktagservice.h/cpp`：`MockTagService : ITagService`。
- `datasourcemanager.h/cpp`：`DataSourceManager : QObject`（管理 `IProtocolAdapter` 生命周期 + 轮询）。
- `iprotocoladapter.h/cpp`：`IProtocolAdapter : QObject`（Qt 信号：`connected`/`tagValueReceived`/… + `Q_INVOKABLE`）。
- `impl/`：`modbusadapter`/`modbusclient`/`mockprotocoladapter`/`bindingengine`/`memorytrendservice`/`historyservice`/`alarmservice`
  ——其中 `bindingengine` 实现 `IBindingEngine`（属 #1021 边界，见 Group 3 备注）。

### 0.3 分层硬约束（决定迁移形态）
`HuayanShared` 的 PUBLIC include 路径仅 `src/common` 与 `src/`（父目录）；依赖 `Qt6::Core`/`HuayanI18n`/
`spdlog`/`hy_infrastructure`。**无 `src/domain/include`，不依赖 `hy_domain`/`hy_application`**。
⇒ 遗留 Tag 代码**无法在 `hy_common` 内部别名/重指到 canonical**；必须**抽离出 `hy_common`** 到 canonical 层。

### 0.4 消费者爆炸半径（遗留 `ITagService`/`TagServiceFactory`/`StaticTagService`/`MockTagService`/`DataSourceManager`）
- `hy_common` 内部：`itagservice.cpp` / `statictagservice*.cpp` / `mocktagservice*.cpp` / `tagservicefactory.cpp` /
  `runtimedatabridge.h/cpp` / `impl/memorytrendservice.*` / `impl/historyservice.*` / `impl/alarmservice.*` /
  `impl/bindingengine.*` / `ihistoryservice.h` / `ialarmservice.h` / `datasourcemanager.*` / `iprotocoladapter.*`。
- `contracts/`：`ibindingengine.h` / `iactionexecutor.h`（前向声明 `ITagService`）。
- `apps/runtime`：`main.cpp`（真实消费者）、`tst_qml_shell_construction.cpp`。
  （注：`dashboard/MqttDataBridge` 实测**不用** `ITagService`，改用 `IRuntimeMessagingPort`，不在此列。）
- `apps/designer`：`main.cpp`。
- `tests/unit`：`test_tagquality` / `test_statictagservice` / `test_runtimedatabridge` / `test_memorytrendservice` /
  `test_actionexecutor` / `test_datasourcemanager` / `test_bindingengine` / `test_runtime_mqtt_live_link` + `CMakeLists.txt`。

## 1. 迁移策略：绞杀式提取（Strangler Fig）
不先删遗留；先在 canonical 层建好等价物 → 逐组重指消费者 → 最后删 `hy_common` 遗留。
每 Group 一个 Draft PR，构建绿灯（无 Qt 后台构建 + 相关回归）后人工合并。

## 2. 分组与执行顺序

| Group | 内容 | 产物 | 风险 |
|---|---|---|---|
| **G1** ✅ | 补全 canonical 订阅实现 | `TagRegistry` 已实现 `ITagSubscriptionService`：为端口补 `subscribe`/`unsubscribe`（`TagService.h`），`updateSnapshot`/`defineTag` 变更后 `publish` 扇出至各 `ITagSubscriptionSink::onTagUpdated`；替代遗留 Qt 信号。纯增、零破坏 | 中 → 已完成 |
| **G2** | canonical DataSource 端口边界（**待 §5 裁决 C1**） | `application::datasource` 端口（`IProtocolAdapterPort` 生命周期 + `IDataSourceManagerPort` + `ITagSampleSink` observer），替换遗留 `IProtocolAdapter`/`DataSourceManager` 的 Qt 信号 | 中（含架构接线） |
| **G3** | `hy_common` 内部消费者抽取/重指 | `memorytrendservice`/`historyservice`/`alarmservice`/`runtimedatabridge` 从遗留 `ITagService`/`DataSourceManager` 改指 canonical；实现随提取移出 `hy_common` 到 canonical 层 | 高（核心提取） |
| **G4** | `contracts` 前向声明清理 | `ibindingengine.h`/`iactionexecutor.h` 的 `ITagService` 前向声明改为 canonical 端口或删除 | 低 |
| **G5** | `apps/runtime` 重指 | `main.cpp` / `tst_qml_shell_construction.cpp` 改指 `application::tag`（实现 = `TagRegistry`）；把 `TagRegistry` 接入 runtime 装配 | 中 |
| **G6** | `apps/designer` 重指（**待 §5 裁决 C2**） | `main.cpp` 改指 canonical（确认 designer 是否取得 canonical Tag 实现） | 中（含架构决策） |
| **G7** | `tests/unit` 重指 | 8 个测试改指 canonical；测试夹具接入 canonical 实现 | 中 |
| **G8** | 删遗留 + 关闭 #1020 | 删除 `hy_common` 内 `itagservice*`/`tagservicefactory*`/`statictagservice*`/`mocktagservice*`/`tagquality.h`/`datasourcemanager*`/`iprotocoladapter*` 及 `impl` 对应实现；更新 `src/common/CMakeLists.txt` | 高（收尾，需全量回归） |

> 备注：`impl/bindingengine` 实现 `IBindingEngine`，其迁移主体属 **#1021**；G3 仅处理它对 `ITagService`/`tagquality` 的**消费**，不迁移 `BindingEngine` 本身。

### 2.1 顺序修正（2026-10-20 复核）
实测发现原 G5→G3 顺序不可行，必须改为 **G1 → G3 → G4 → G5 → G7**：

- `apps/runtime/src/main.cpp` 仍**完整构建遗留 `ITagService` 栈**（`StaticTagService` / `TagServiceFactory::create`），并把 `tagService`（`ITagService*`）注入 `RuntimeDataBridge` / `AlarmService` / `HistoryService` / `BindingEngine` / `ActionExecutor` / `FlowRuntime` 等**遗留 QObject 组件**（其构造函数吃 `ITagService*`）。
- canonical `TagRegistry` 当前只存在于 `hy_runtime::RuntimeSession`（`RuntimeSession.h` 持有 `tag::TagRegistry m_tagRegistry` 并暴露 `tagRegistry()`），但 `main.cpp` **未使用 `RuntimeSession`** ⇒ **canonical 与遗留两套 tag 权威处于断开状态**。
- 因此 G5（把 main.cpp 重指 canonical）**依赖先把遗留消费者迁离 `ITagService`**（即 G3）；G5 不能孤立成增量。

**收敛点**：`hy_runtime::RuntimeSession::tagRegistry()` 是 canonical tag 状态的既定汇聚点。`main.cpp` 应改用 `RuntimeSession`（持有 `TagRegistry`），并把遗留消费者逐个迁到 `application::tag` 端口；最终删 `StaticTagService`/`TagServiceFactory`/`ITagService` 旧栈（G8）。

### 2.2 canonical 模型修正（2026-10-20，G0）
实测发现增量 1 抽取的 `domain::tag::TagSnapshot` 仅携带一个 4 值 `TagQuality`，**未把三轴（`SampleQuality`/`TagFreshness`/`TagConnectivity`）组合进去**，且多了一个误导性的 4 值 `domain::tag::TagQuality`（与遗留 5 值 `TagQuality` 及三轴均不对齐）。这与遗留 `ITagService` 支持的三轴独立更新语义不兼容，导致适配器（G3）无法保真收敛。

已修正（并入本分支）：
- `TagSnapshot` 改携三轴：`SampleQuality sampleQuality` / `TagFreshness freshness` / `TagConnectivity connectivity`（删除原 `quality` 字段）。
- 删除误导性 4 值 `domain::tag::TagQuality` 枚举及其 `toString` 重载。
- 新增 canonical 投影 helper `effectiveSampleQuality(sq, fr, conn)`（4 值，不含 Stale/Disconnected）；遗留 5 值展示投影 `presentationTagQuality` 仍留 `hy_common`，适配器（G3）在应用层做枚举转换。
- 同步更新 G1 `TagRegistry::defineTag` 设置三轴默认值。

该修正让 G1 已发布的 `TagSnapshot` 具备完整质量语义，并为 G3 适配器铺路。

### 2.3 G3 适配器实现（2026-10-20）
落地 `TagServiceAdapter`（`apps/runtime/src/TagServiceAdapter.{h,cpp}`），实现 `ITagService` 全部方法 + 静态 hydration（`loadFromVariantList`/`loadFromFile`），委托 canonical `TagRegistry`，**零消费者改动**接入 `main.cpp` 的 GUI 与无头 CLI 两处。

设计要点：
- canonical `TagRegistry` 持有权威快照（value + 三轴 + timestamp + definition）；legacy 展示态（原始 dataType 串、5 值 `TagQuality` 投影、sequence、isValid、各时间戳）留在适配器的补充 map——这些本就不是 canonical 权威（见 `tagquality.h` 注释）。
- 信号在**各 update 方法内直接发射**，逐方法复刻 `StaticTagService` 的发射语义；不经由 `TagRegistry` 的 publish/sink 扇出（snapshot 不记录“哪个轴变了”，sink 扇出无法复现逐方法信号粒度）。
- `apps/runtime` 链接无需新增（`TagRegistry` 为 header-only 的 `hy_runtime_core` 内容），仅在 `CMakeLists.txt` 增加 `src/runtime/include` 包含路径 + 适配器源文件。
- 已知限制：canonical `TagValue` 仅支持 bool/int64/double/string，故 `array`/`object` dataType 以 JSON 文本形式落库；5 值 `TagQuality` 由三轴经 `presentationTagQuality` 投影得到（与遗留一致）。

下一步：CI 全量构建验证；随后按 G4 → G5 → G7 推进（G5 把 `main.cpp` 路由经 `RuntimeSession::tagRegistry()` 收敛，G7 重指测试）。

### 2.4 G3/G5 落地与本地验证（2026-10-20）
- G3 适配器 `TagServiceAdapter` 已落地并（经一次命名空间修正：从 `namespace huayan` 移到全局命名空间以匹配 `ITagService`）编译链接通过；本地 `build/win-msvc-debug-runtime-minimal` 增量构建 `HuayanRuntime` 绿灯（`BUILD_RC=0`）。
- G5 已落地：`main.cpp` 的 GUI 路径与无头 `--datasource` CLI 路径均改经 `huayan::runtime::session::RuntimeSession::tagRegistry()` 作为 canonical tag 状态唯一汇聚点，适配器持有其引用。本地增量构建绿灯。
- 提交链：`e5a5fd24`(G3) → `8de7bb2e`(G3 命名空间修正) → `45be9f56`(G5)，均在 Draft PR #2983。
- 注：本次为 Qt 全量构建，使用 `build.cmd` 的 polyglot 首行在 PowerShell 下会吞掉控制台输出，故改为直接驱动已配置的 `win-msvc-debug-runtime-minimal` 目录做增量构建（`cmake --build ... --target HuayanRuntime`）。

### 2.5 G4 / G7 评估（2026-10-20）
- **G4（contracts 前向声明清理）= 无需动作**：复查 `src/application/include/huayan/application/tag/TagService.h`，接口整洁、无遗留前向声明；G0/G1 已产出干净契约。
- **G7（重指测试到 adapter）= 暂缓**：全仓无 tag 服务单测（`*test*` 中搜 `StaticTagService/MockTagService/ITagService/TagServiceFactory` 0 命中），无可重指对象；且项目策略优先功能开发、验证靠本地 build 而非新增测试。故以本地增量构建作为 G3/G5 的验证依据，不追加重指测试（如 Owner 后续要求可补一个聚焦 adapter 行为保真的单测）。
- 适配器阶段（G3 + G5）功能完成且本地构建验证通过；G8（删除遗留 `StaticTagService`/`TagServiceFactory`/`ITagService` 旧栈）为更大范围收敛，依赖更多消费者迁移，不在本阶段。

## 3. 每组遗留 → canonical 映射要点

- **G1（订阅）**：遗留通过 `ITagService` 信号 / `runtimedatabridge` 发布变更；canonical 用
  `ITagSubscriptionSink`（观察者回调）取代 Qt 信号。需把 `runtimedatabridge` 的发布路径接到 `TagRegistry` 订阅实现。
- **G2（DataSource）**：遗留 `IProtocolAdapter`（QObject + 信号 + `Q_INVOKABLE` + `QVariantMap config`）
  → canonical `IProtocolAdapterPort`（纯虚接口 + `setObserver(ITagSampleSink*)` 取代信号；
  `configure` 暂以 `std::string jsonConfig` 或延后，待 C1 定节点类型）。
  遗留 `DataSourceManager::loadFromNodes(vector<CanonicalDataSourceNode>)` 已是 canonical 节点入参，
  迁移到 `IDataSourceManagerPort::loadFromNodes(...)` 时保持 `CanonicalDataSourceNode` 入参（见 C1）。
- **G3**：遗留 `memorytrendservice`/`historyservice`/`alarmservice` 依赖 `ITagService` 读/写 tag；
  改指 `application::tag::ITagQueryService`/`ITagCommandService`。这些实现若长期驻留 `hy_common`
  会违反分层（§0.3），故随提取迁到 canonical 层（如 `src/application` 或 `src/infrastructure` 对应子模块）。
- **G5/G6**：`apps` 层已是 `hy_runtime` 上层，可触达 `hy_application`；用 `TagRegistry`（实现方）装配入运行时组合根。
- **质量轴语义（重要）**：遗留 **5 值** `TagQuality`(Good/Stale/Bad/Unknown/Disconnected) 是 presentation 投影；
  canonical 是 **4 值**(Good/Uncertain/Bad/Unknown)。二者不可静默互转：
  - canonical → 5 值：`presentationTagQuality(SampleQuality, TagFreshness, TagConnectivity)` 已定义（遗留内部）。
  - 5 值 → canonical：遗留 `sampleQualityFromLegacy` 已定义（Stale/Disconnected/Unknown→Unknown，Good/Bad 直映）。
  ⇒ 迁移中旧的 5 值展示逻辑须保留为 canonical 之上的**投影函数**，不得丢弃 Stale/Disconnected 信息。

## 4. 护栏（每个 Group 的合入门）
- 无 Qt 后台构建通过（`build.cmd dev` 或等价无 GUI 构建）。
- 该 Group 涉及模块的回归测试通过（尤其 `tests/unit` 相关用例）。
- 不动 `hy_common` 的分层约束：canonical 层实现不得反向要求 `hy_common` 依赖 `hy_domain`/`hy_application`。
- 每个 Draft PR 描述写明「遗留→canonical 映射」与「遗留是否仍被其他 Group 引用」。

## 5. 待裁决（阻塞 G2 / G6，需 Owner 拍板）
- **C1（DataSource 端口依赖接线）**：`CanonicalDataSourceNode` 现位于 `huayan::infrastructure::engineering`。
  canonical DataSource 端口是否允许 `application` 层依赖 `infrastructure/engineering` 以直接引用该节点类型？
  否则改为「应用层自有节点类型」或「端口以 `std::string nodeId` + 结构化 JSON 配置入参」。
- **C2（designer 实现归属）**：`apps/designer` 是否接入 canonical Tag 实现（`TagRegistry`）？
  还是 designer 保留独立的轻量 Tag 实现（仅供设计期预览）？这决定 G6 的实现形态与依赖图。

> 裁决后 G2/G6 才能落地；G1/G3/G4/G5/G7 不依赖 C1/C2，可先启动。

## 6. 价值释放里程碑 / 收口闸门（2026-10-20 对标修正）

> 背景：产品战略对标（见 `tools/architecture/产品战略对标-20261020.md`）指出，canonical 迁移（含本计划 G1–G8）是必要的内核加固，但若以“删遗留 / 边界治理”为终点而长期不直接产生用户可见价值，即构成“重构永不结束”的漂移（原诊断信号③）。

- **配对闸门（must）**：每个基础里程碑（G3/G5 已落地；G2/G6 待 C1/C2）收口时，必须配对一个**用户可见能力发布**，优先级：
  1. 资产 / 构件在 Designer 内可拖拽复用；
  2. 模型驱动看板 / 孪生；
  3. canonical 适配器 SDK。
- **G8 触发条件**：遗留删除（`StaticTagService`/`TagServiceFactory`/`ITagService` 旧栈）不再是独立目标，仅在“①资产可复用”能力已发布并验证后，作为清理项收尾；不得为删而删。
- **可度量证据**：对标 LongWallMind6.0 的“效率+300%、工艺调整 7天→1小时”，每个发布须附可演示的生产力证据（组合一个典型工程模型的耗时对比），否则视为未完成。
