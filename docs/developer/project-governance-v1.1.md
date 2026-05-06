# Huayan 项目治理规则 V1.1

目标版本：V1.1.0.0 起适用  
文档状态：项目治理草案，供项目负责人审查后执行  
适用范围：Huayan SCADA 代码、文档、产品规划、UI/UX 设计、验证与发布收口

---

## 1. 治理目标

Huayan V1.1.0.0 以后，项目治理不再只围绕“功能是否完成”判断，而要围绕以下问题判断：

1. 是否符合模型驱动路线。
2. 是否保持 `main` 稳定。
3. 是否区分 CI 自动验证和宿主机人工验收。
4. 是否避免把文档、设计、代码、验证混在一个不可审查 PR 中。
5. 是否按 PR 类型给出匹配的验证要求。
6. 是否能让项目负责人快速判断：可合并、需修改、可延期、不可纳入。

Huayan 长期定位为：**模型驱动的分布式工业应用平台**。

V1.1.0.0 的治理重点是保证 DataFlow、EventFlow、ProtocolAdapter、AlarmState、TrendService 这些最小闭环按模型化方式推进，而不是退化为传统 SCADA 功能堆砌。

---

## 2. CI 与宿主机验收分工

### 2.1 CI 负责什么

CI 负责稳定、可重复、自动化的基础质量验证。

CI 必须覆盖：

- CMake 配置是否通过。
- Windows / Ubuntu 基础构建是否通过。
- 编码检查是否通过。
- 基础单元测试或 smoke test 是否通过。
- 文档路径、文件名、Markdown 基础格式是否无明显错误。
- PR 是否引入不允许的文件类型，例如字体包、大量截图、设计源文件。
- 对代码 PR，至少确认构建链路不被破坏。

CI 不负责判断：

- GUI 视觉是否符合评审标准。
- Runtime 真实窗口是否在目标宿主机上显示正常。
- Designer 交互是否符合产品体验。
- 工业样例是否具备评审级表达力。
- 模型驱动方向是否符合产品路线。
- 是否可以关闭 Issue。

### 2.2 宿主机验收负责什么

宿主机验收负责 CI 无法可靠覆盖的本地真实体验。

宿主机验收必须覆盖：

- Designer 可视化启动。
- Runtime 无参数启动。
- Runtime `--project` 启动。
- install/package 解压后运行。
- 样例工程真实加载。
- GUI 截图或录屏证明。
- Windows 真实环境资源路径、Qt DLL、QML import、平台插件完整性。
- headless 环境无法覆盖的交互体验。

### 2.3 PASS / FAIL / SKIP 定义

| 状态 | 定义 | 是否可作为通过 |
|---|---|---|
| PASS | 验证执行完成且结果满足验收标准 | 可以 |
| FAIL | 验证执行完成但结果不满足标准，或出现构建/运行错误 | 不可以 |
| SKIP | 当前环境不具备执行条件，明确跳过并说明原因 | 不等于 PASS |

要求：

- headless 不允许挂起。
- SKIP 必须显式说明原因。
- SKIP 不允许伪装成 PASS。
- GUI 发布体验必须通过宿主机验收，不得只用 headless CI 代替。

---

## 3. PR 类型与验证要求

### 3.1 文档 PR

适用范围：

- 产品规划。
- PRD。
- Roadmap。
- Release Notes。
- Known Limitations。
- 项目治理文档。

要求：

- 不修改代码。
- 不提交截图、字体、设计源文件，除非任务明确允许。
- 必须说明目标版本。
- 必须说明是否影响当前发布。
- 必须说明是否为模型驱动路线的一部分。

验证要求：

- CI 通过 Markdown / 基础构建检查。
- 项目负责人审查内容边界。
- 文档 PR 不要求宿主机 GUI 验收。

### 3.2 UI/UX 设计 PR

适用范围：

- 高保真设计文档。
- 页面结构图。
- 状态机设计。
- 组件使用说明。
- 交互说明。

要求：

- 必须包含页面结构、状态、字段、交互、组件使用说明。
- V1.1.0.0 设计必须体现模型驱动：DataFlow、EventFlow、ProtocolAdapter、AlarmState、TrendService。
- 不得只给概念文案。
- 不得提交字体文件。
- 截图必须少量、必要、可审查。

验证要求：

- CI 通过基础检查。
- 产品经理或项目负责人确认设计是否可转研发。
- 如包含可运行 HTML 原型，应说明运行方式。

### 3.3 代码 PR

适用范围：

- C++ / Qt / QML 实现。
- CMake 修改。
- Runtime / Designer / shared 模块实现。
- 测试脚本和验证脚本。

要求：

- 必须绑定明确 Issue 或任务编号。
- 必须说明目标版本。
- 必须说明是否影响 V1.0.0.0 发布稳定性。
- 必须提供验证命令或宿主机验证步骤。
- 不得夹带无关文档大改。

验证要求：

- CI 必须通过。
- 涉及 GUI 启动、Runtime、install/package 的 PR 必须提供宿主机验收结果。
- 涉及资源路径、QML import、Qt deploy 的 PR 必须说明 Windows 实测结果。

### 3.4 发布收口 PR

适用范围：

- Release Notes。
- Known Limitations。
- Final Verification。
- 发布包结构说明。
- release-gates。

要求：

- 不得写“已正式发布”，除非项目负责人明确进入发布后文档。
- 必须明确 V1.0.0.0 是开源 SCADA 基础框架与体验版。
- 必须明确不是完整工业现场 SCADA。
- 必须区分 CI/headless 和宿主机 GUI 验收。

验证要求：

- 文档 CI 通过。
- 项目负责人审查。
- 关键 GUI 体验需宿主机验收报告支撑。

---

## 4. 执行者职责

### 4.1 产品经理

负责：

- 定义版本定位、发布边界和不做范围。
- 拆分 PRD、Issue、Roadmap。
- 判断需求是否回压当前发布。
- 保证 V1.1.0.0 以后按模型驱动路线组织。
- 审查文档是否可直接交给研发执行。

不得：

- 把 V1.0.0.0 包装成完整工业现场 SCADA。
- 用传统功能堆砌替代模型驱动路线。
- 未验证就声明 CI success 或 GUI PASS。

### 4.2 UI/UX 设计

负责：

- 输出真实设计稿或可执行的高保真设计说明。
- 将 DataFlow、EventFlow、AlarmState 等模型转译为可视化交互。
- 明确页面结构、状态机、字段、组件与验收标准。

不得：

- 只输出概念文档。
- 用大段文字替代设计结构。
- 提交字体文件或不可审查的设计源文件。

### 4.3 Trae

负责：

- 代码实现。
- QML / C++ / CMake 修改。
- 验证脚本和最小闭环实现。
- 按分支和 PR 要求提交可审查变更。

不得：

- 直接推 main。
- 无任务边界地扩展功能。
- 混入无关重构。
- 只改代码不提供验证说明。

### 4.4 DeepSeek

负责：

- 架构审查。
- PR 复核。
- 质量门禁建议。
- release-gates 和 headless 治理建议。
- 复杂模型边界审查。

不得：

- 创建不符合项目模板的 Issue。
- 用自创字段替代仓库模板字段。
- 在未验证时关闭发布阻断 Issue。

### 4.5 项目负责人

负责：

- 最终合并判断。
- 发布节奏控制。
- 是否关闭 Issue。
- 是否接受 SKIP。
- 是否允许延期。
- 是否允许变更发布边界。

---

## 5. 分支生命周期

### 5.1 分支命名

建议规则：

| 类型 | 分支前缀 | 示例 |
|---|---|---|
| 产品文档 | `docs/` | `docs/model-driven-roadmap-followup` |
| 设计文档 | `docs/design-` | `docs/design-v1.1-protocol-alarm-hifi` |
| 功能开发 | `feature/` | `feature/v1.1-dataflow-binding-ui` |
| 修复 | `fix/` | `fix/runtime-qml-import-path` |
| 发布收口 | `release/` | `release/v1.0.0.0-candidate` |
| 验证治理 | `chore/` | `chore/release-gates-headless` |

### 5.2 生命周期

```text
创建分支
  → 提交最小可审查变更
  → 创建 PR
  → CI 检查
  → 宿主机验收（如需要）
  → 负责人审查
  → 合并 / 修改 / 关闭
  → 删除或归档分支
```

### 5.3 分支要求

- 分支必须基于最新 main 创建。
- PR 创建前必须确认 compare main 不 behind，除非负责人允许。
- 一个分支只服务一个明确目标。
- 不允许长期堆积多个无关任务。
- 已合并 PR 不再追加变更，需要 follow-up PR。

---

## 6. 合并顺序

### 6.1 基本顺序

推荐顺序：

```text
产品定位 / PRD
  → UI/UX 高保真设计
  → 架构骨架
  → 最小代码闭环
  → 样例工程
  → 验证脚本
  → 发布说明 / Known Limitations
```

### 6.2 V1.1.0.0 推荐合并顺序

```text
1. 模型驱动 Roadmap / Vision
2. V1.1.0.0 PRD：DataFlow / EventFlow / ProtocolAdapter / AlarmState / TrendService
3. UI/UX 高保真设计：数据流、事件链、状态机
4. BindingEngine / ActionExecutor / RuntimeDataBridge 骨架
5. ProtocolAdapter：Modbus TCP / MQTT 最小节点
6. AlarmState / TrendService 最小服务
7. Designer UI：DataFlow / EventFlow 编辑入口
8. 样例工程与验证脚本
```

### 6.3 合并门槛

- 文档 PR：内容边界正确，CI 通过。
- 设计 PR：可转研发执行，CI 通过。
- 代码 PR：CI 通过，必要宿主机验收通过。
- 发布 PR：release-gates、Known Limitations、宿主机验收报告齐全。

---

## 7. 模型驱动术语

### 7.1 DataFlow

数据从数据源节点到组件属性的模型化链路。

```text
DataSourceNode / Tag / sourcePath → Transform / Fallback → ComponentProperty
```

Binding UI 应表述为 DataFlow 定义器，不应表述为普通属性配置面板。

### 7.2 EventFlow

事件从触发源到 Runtime 分发器和结果反馈的模型化链路。

```text
TriggerEvent → ActionModel → RuntimeDispatcher → Result / Log / State Feedback
```

Action UI 应表述为 EventFlow 定义器，不应表述为按钮行为配置。

### 7.3 ProtocolAdapter

外部协议进入 Huayan 运行模型的适配节点。

```text
ExternalDevice / Broker → ProtocolAdapter → DataSourceNode → RuntimeDataBridge
```

Modbus TCP、MQTT 应表述为 ProtocolAdapter 数据源节点，不应表述为 UI 直接接协议。

### 7.4 AlarmState

由规则驱动的告警状态机。

```text
RuleDefinition + TagValue → AlarmStateMachine → active / acknowledged / cleared
```

AlarmService 应表述为 AlarmState 状态机服务，不应表述为告警列表。

### 7.5 TrendService

对 DataFlow / TagValue 进行采样、缓存和查询的时间序列服务。

```text
DataFlow / TagValue → SamplingPolicy → TimeSeriesBuffer → TrendView
```

Trend 不应表述为曲线控件，而应表述为数据流观察节点和时间序列服务。

### 7.6 ServiceGraph

描述 Runtime 中各模型服务节点依赖关系的运行图。

```text
DataFlow + EventFlow + ProtocolAdapter + AlarmState + TrendService → ServiceGraph
```

V1.2.0.0 应围绕 ServiceGraph、工程校验器、运行模型增强、权限审计推进。

### 7.7 Distributed Runtime

多个 Runtime 节点基于同一工程模型协同运行的长期方向。

```text
Engineering Workstation → Model Package → Edge Runtime / Panel Runtime / Gateway Runtime
```

该能力属于 V2.0.0.0+ 长期平台化方向。

---

## 8. 禁止性规则

1. 不允许直接推 main，除非项目负责人明确授权。
2. 不允许把 V1.0.0.0 宣传为完整工业现场 SCADA。
3. 不允许用传统功能堆砌替代模型驱动路线。
4. 不允许把 SKIP 写成 PASS。
5. 不允许 CI 未完成时声称 CI success。
6. 不允许关闭 Issue 代替真实验收。
7. 不允许在一个 PR 中混入无关代码、文档、截图和设计源文件。
8. 不允许提交字体文件。
9. 不允许将 QML 组件直接耦合真实协议。
10. 不允许跳过 ProjectDocument / RuntimeDataBridge 直接形成私有运行逻辑。
