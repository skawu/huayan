> Status: superseded
> 本文档为历史版本规划记录，不作为当前产品事实源。
> 当前事实源请参考：
> - `docs/00-project/documentation-index.md`（文档索引）
> - `docs/01-product/product-rebaseline.md`（产品重基线）
> - `docs/02-roadmap/v0.1-runtime-release-gate.md`（当前路线图）
> - `docs/01-product/business-architecture.md`（业务架构）
> - `docs/03-architecture/technical-architecture.md`（技术架构）
> - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`（Runtime 架构）
> 
> worker 不得以此文档作为当前任务领取或发布裁决的依据。

# Huayan SCADA 产品长期愿景与版本路线图（模型驱动版）

## 1. 长期定位

Huayan 的长期定位不是传统 SCADA 功能堆砌，而是：

**模型驱动的分布式工业应用平台。**

Huayan 仍然面向 HMI/SCADA 场景，但产品主线不再是简单叠加“画面、协议、告警、趋势、权限”等孤立功能，而是围绕工业应用模型展开：

```text
工程模型 → 数据流模型 → 事件流模型 → 服务图模型 → 分布式运行模型 → 工业应用生态
```

在这个定位下：

- Binding UI 不是配置控件属性，而是定义 DataFlow。
- Action UI 不是配置按钮行为，而是定义 EventFlow。
- Modbus / MQTT 不是孤立协议接入，而是 ProtocolAdapter 数据源节点。
- Alarm 不是告警列表，而是规则驱动的 AlarmState 状态机。
- Trend 不是曲线控件，而是面向 DataFlow 的时间序列服务。

## 2. V1.0.0.0：基础框架与体验版

V1.0.0.0 定位为：**开源 SCADA 基础框架与体验版**。

V1.0.0.0 的目标是证明最小工程闭环成立：

- Designer / Runtime 可运行。
- `.hy` 工程文件可打开、保存、加载。
- RuntimeDataBridge 可以驱动画面。
- 共享组件和资源体系可复用。
- 样例工程可展示基础工业画面。
- install/package 可运行。
- 可视化启动验收可执行。

V1.0.0.0 不承诺完整工业现场 SCADA，不承诺真实现场投产能力。

## 3. V1.1.0.0：模型驱动最小闭环

V1.1.0.0 不再以传统 SCADA 功能清单为主线，而是建立第一批模型驱动能力闭环。

### 3.1 DataFlow 最小闭环

对应能力：Binding UI、BindingEngine、RuntimeDataBridge。

目标：

```text
DataSourceNode / Tag / sourcePath → DataFlow → ComponentProperty
```

验收方向：Designer 可定义数据流，Runtime 可消费数据流，组件属性由模型驱动而非手写 QML 私有逻辑驱动。

### 3.2 EventFlow 最小闭环

对应能力：Action UI、ActionExecutor、Runtime dispatcher。

目标：

```text
TriggerEvent → ActionModel → RuntimeDispatcher → Result / Log / State Feedback
```

验收方向：Designer 可定义事件触发链，Runtime 可注册、触发、模拟执行并输出结构化结果。

### 3.3 ProtocolAdapter 最小闭环

对应能力：Modbus TCP、MQTT。

目标：

```text
ExternalDevice / Broker → ProtocolAdapter → DataSourceNode → RuntimeDataBridge
```

验收方向：Modbus TCP 与 MQTT 作为可替换数据源节点进入统一 DataFlow，而不是让 UI 直接连接协议。

### 3.4 AlarmState 最小闭环

对应能力：AlarmService。

目标：

```text
RuleDefinition + TagValue → AlarmStateMachine → Active / Acknowledged / Cleared
```

验收方向：告警由规则驱动状态机产生，而不是静态告警列表或 UI 占位。

### 3.5 TrendService 最小闭环

对应能力：趋势采样、内存时间序列、趋势组件。

目标：

```text
DataFlow / TagValue → SamplingPolicy → TimeSeriesBuffer → TrendView
```

验收方向：趋势数据来自统一数据流采样，而不是组件内部模拟曲线。

## 4. V1.2.0.0：运行模型增强与工程治理

V1.2.0.0 重点不是继续堆 UI 功能，而是让工程模型更可靠、可验证、可治理。

核心方向：

- **ServiceGraph**：描述 DataFlow、EventFlow、ProtocolAdapter、AlarmState、TrendService 之间的服务依赖关系。
- **工程校验器**：校验 `.hy` 工程中的节点、边、tag、sourcePath、action、alarm rule、service dependency。
- **运行模型增强**：Runtime 加载工程后形成可诊断的运行模型，而不是只加载页面。
- **权限审计**：为 EventFlow、AlarmState、操作确认和后续控制动作提供权限与审计基础。
- **工程迁移与兼容**：schemaVersion、模型迁移、错误修复建议。

## 5. V2.0.0.0+：分布式工业应用生态

V2.0.0.0+ 的方向是平台化，而不是单机 SCADA 功能集合。

长期方向：

- **Distributed Runtime**：多个 Runtime 节点协同运行工程模型。
- **Visual Flow Editor**：可视化编辑 DataFlow、EventFlow、AlarmState、ServiceGraph。
- **边缘协同**：工程模型在工程师工作站、边缘网关、工控机、嵌入式设备之间分发和运行。
- **模型驱动工业应用生态**：组件、协议适配器、服务节点、行业模板以模型契约扩展。
- **可观测与诊断**：运行模型、数据流、事件流、状态机可观测。
- **开放集成**：面向外部系统提供稳定模型接口和运行接口。

## 6. 长期兼容方向

Huayan 不把某个工业标准作为当前产品卖点。

未来可研究工业标准模型导入/导出能力，使 Huayan 工程模型能够与外部工业建模工具、工程文件或行业标准模型进行互操作。

该方向应作为长期兼容能力研究，不作为 V1.1.0.0 或 V1.2.0.0 的发布承诺。

## 7. 路线图维护规则

- 正式版本号必须使用四级格式：V1.0.0.0、V1.1.0.0、V1.2.0.0、V2.0.0.0。
- V1.0.0.0 不包装为完整工业现场 SCADA。
- V1.1.0.0 不以功能堆砌为主线，必须围绕 DataFlow / EventFlow / ProtocolAdapter / AlarmState / TrendService 组织。
- V1.2.0.0 必须围绕 ServiceGraph、工程校验器、运行模型增强、权限审计推进。
- V2.0.0.0+ 必须服务于分布式 Runtime、可视化流编辑、边缘协同和模型驱动生态。
