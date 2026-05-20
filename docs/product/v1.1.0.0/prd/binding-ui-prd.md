> Status: scoped-reference
> 本文档为特定功能的 PRD 或设计参考，不作为当前产品或技术架构事实源。
> 如与 canonical 架构冲突，请以以下文档为准：
> - `docs/00-project/documentation-index.md`
> - `docs/01-product/business-architecture.md`
> - `docs/03-architecture/technical-architecture.md`
> - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`

# Huayan SCADA V1.1.0.0 PRD：DataFlow 定义器（Binding UI）

目标版本：V1.1.0.0

文档状态：PRD 草案，供负责人审查与研发排期使用。

## 1. 产品定位

Binding UI 不是“给控件配一个值”的配置面板，而是 **DataFlow 定义器**。

它服务于 Huayan 长期定位：**模型驱动的分布式工业应用平台**。

它定义的是：

```text
DataSourceNode / Tag / sourcePath → DataFlow → Transform / Fallback → ComponentProperty
```

用户在 Designer 中编辑的不是控件细节，而是工程模型中的数据流边：数据从哪里来、经过什么路径、失败时如何兜底、最终驱动哪个可视化属性。

## 2. 背景

Huayan 已具备 ProjectDocument、tags、bindingModels、RuntimeDataBridge 与 `.hy` 工程加载基础。V1.1.0.0 需要把 bindingModels 提升为 Designer 可视化编辑的 DataFlow 模型对象。

DataFlow 是后续 ProtocolAdapter、AlarmState、TrendService、ServiceGraph 的基础。没有 DataFlow，协议、告警、趋势都会退化为孤立功能。

## 3. 用户场景

系统集成商打开泵站样例，选中压力数值卡片，在 Binding UI 中定义：

```text
Source Node: static_demo 或 modbus_pump_station
Tag: pump_01
sourcePath: pressure.value
Target: pressure_card.value
Fallback: 0
```

保存后，`.hy` 工程中形成一条 DataFlow bindingModel。Runtime 加载工程时，RuntimeDataBridge 按该数据流把 `pump_01.pressure.value` 推送到 `pressure_card.value`，页面显示压力值。

## 4. 功能范围

### 4.1 DataFlow 列表

- Inspector 增加 Bindings Tab。
- 选中组件后显示与该组件相关的 DataFlow 定义。
- 支持新增、编辑、删除 bindingModel。
- 支持空状态：未选中组件、当前组件暂无 DataFlow。

### 4.2 数据源端

- 支持选择数据源节点或 tag。
- 支持输入或选择 sourcePath。
- 支持显示 tag 数据类型、质量状态和说明。
- tag 不存在时给出模型校验错误。

### 4.3 目标端

- 支持选择当前组件的可绑定属性。
- 优先从组件 metadata 中读取可绑定属性。
- 无 metadata 时允许手动输入，但标记为未校验属性。

### 4.4 兜底与校验

- 支持 fallbackValue。
- 支持基础类型校验：string / number / bool。
- 支持保存前模型检查：tag 是否存在、targetItemId 是否存在、targetProperty 是否为空。

### 4.5 工程写回

- UI 结果必须写回 ProjectDocument.bindingModels。
- 保存 `.hy` 后 Runtime 可以直接消费该 DataFlow 模型。
- 不允许只保存在 UI 临时状态中。

## 5. 不做什么

- 不做复杂表达式引擎。
- 不做脚本绑定。
- 不做多 tag 聚合计算。
- 不做生产级在线调试器。
- 不做真实协议参数配置。
- 不让 QML 组件直接访问协议或数据源。

## 6. 数据模型示例

```json
{
  "id": "binding_pressure_value",
  "type": "dataFlow",
  "source": {
    "nodeId": "modbus_pump_station",
    "tag": "pump_01",
    "sourcePath": "pressure.value"
  },
  "target": {
    "itemId": "pressure_card",
    "property": "value"
  },
  "fallbackValue": 0,
  "enabled": true
}
```

## 7. 验收标准

- Designer 可创建至少 1 条 DataFlow bindingModel。
- Designer 可编辑和删除已有 DataFlow。
- 保存后的 `.hy` 包含完整 source、target、fallback 信息。
- Runtime 加载保存后的工程后，目标组件属性被 RuntimeDataBridge 数据驱动。
- tag 缺失、sourcePath 无效、targetItemId 缺失时有明确错误提示。
- Binding UI 不绕过 ProjectDocument，不直接写 QML 私有状态。
- 场景编辑闭环脚本覆盖至少 1 条 binding 新增或编辑。
- 不影响 V1.0.0.0 已有样例加载。

## 8. 建议执行模型

- Trae：实现 Bindings Tab、选择器、模型写回和基础 UI 校验。
- DeepSeek：审查 DataFlow 模型边界、验收标准和 PR 质量。

## 9. 建议分支

`feature/v1.1-dataflow-binding-ui`
