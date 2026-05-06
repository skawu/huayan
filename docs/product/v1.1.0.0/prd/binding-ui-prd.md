# Huayan SCADA V1.1.0.0 PRD：Designer Binding UI

目标版本：V1.1.0.0

文档状态：PRD 草案，供负责人审查与研发排期使用。

边界说明：
- 不回压 V1.0.0.0 发布。
- V1.1.0.0 聚焦基础工业能力最小闭环。
- 不将 Huayan 包装为完整工业现场 SCADA。

## 背景
Huayan 已具备 ProjectDocument、bindingModels、RuntimeDataBridge 与 `.hy` 工程加载基础，但绑定配置仍主要依赖样例或工程文件结构。V1.1.0.0 需要让用户在 Designer 中完成基础绑定配置。

## 目标
建立 Designer Inspector 的 Bindings Tab 最小闭环，让用户可以为选中组件配置 tag 到组件属性的绑定，并保存到 `.hy` 工程，Runtime 加载后生效。

## 目标用户
- 工业软件开发者：验证 Huayan 的工程编辑能力。
- 系统集成商：快速配置样例工程中的基础数据绑定。
- 学习者：理解 tag、sourcePath、组件属性和 Runtime 显示之间的关系。

## 用户场景
用户打开泵站样例，在 Designer 中选中数值卡片，将 `value` 属性绑定到 `pump_01.pressure`，设置 `fallbackValue`，保存工程后用 Runtime 加载并看到压力值显示。

## 功能范围
### Bindings Tab
- Inspector 增加 Bindings Tab。
- 选中组件后显示该组件相关 binding 列表。
- 支持新增、编辑、删除 binding。
- 支持空状态：未选中组件、当前组件暂无绑定。

### Tag Selector
- 读取当前 ProjectDocument 中 tags。
- 支持按 tag 名称、显示名、类型过滤。
- tag 不存在时给出明确提示。

### Property Selector
- 从组件 metadata 中读取可绑定属性。
- 无 metadata 时允许手动输入属性名，但必须标记为未校验。

### sourcePath 与 fallbackValue
- sourcePath 支持手动输入。
- fallbackValue 支持 string / number / bool 基础值。
- 保存前做基础合法性校验。

### 工程写回
- 新增或修改结果写回 ProjectDocument 的 bindingModels。
- 保存 `.hy` 后 Runtime 可读取。

## 不做什么
- 不做复杂表达式引擎。
- 不做脚本绑定。
- 不做多 tag 组合绑定。
- 不做生产级在线调试。
- 不做真实协议接入配置。

## 数据模型要求
```json
{
  "id": "binding_pressure_value",
  "targetItemId": "pressure_card",
  "targetProperty": "value",
  "tag": "pump_01",
  "sourcePath": "pressure",
  "fallbackValue": 0
}
```

## 验收标准
- Designer 可为至少一个基础组件新增 binding。
- Designer 可编辑和删除已有 binding。
- tag 不存在时有明确错误提示。
- sourcePath 为空或无效时有明确提示。
- 保存后的 `.hy` 包含更新后的 bindingModels。
- Runtime 加载保存后的工程后字段显示正确。
- 场景编辑闭环脚本覆盖至少 1 条 binding 新增或编辑。
- 不影响 V1.0.0.0 已有样例加载。

## 建议执行模型
- Trae：QML UI、Inspector 集成、基础写回。
- DeepSeek：数据模型边界、验收标准、PR 审查。

## 建议分支
`feature/v1.1-designer-binding-ui`
