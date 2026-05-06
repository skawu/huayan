# Huayan SCADA V1.1.0.0 PRD：Designer Action UI

目标版本：V1.1.0.0

文档状态：PRD 草案，供负责人审查与研发排期使用。

边界说明：
- 不回压 V1.0.0.0 发布。
- V1.1.0.0 聚焦基础工业能力最小闭环。
- 不将 Huayan 包装为完整工业现场 SCADA。

## 背景
Huayan 工程模型中已有 actionModels，但 Designer 缺少动作编辑界面。用户无法在 Designer 中配置按钮、动作入口、确认动作或模拟控制请求，只能依赖样例 JSON。

## 目标
建立 Designer Inspector 的 Actions Tab 最小闭环，让用户可以为选中组件配置基础动作，并保存到 `.hy` 工程，Runtime 加载后可展示动作入口或执行模拟动作处理。

## 用户场景
用户选中一个工业按钮，在 Actions Tab 中配置“启动 1# 泵”动作，设置 actionId、actionName、target、confirmRequired 和 payload，保存工程后 Runtime 中显示动作入口并可触发模拟日志。

## 功能范围
### Actions Tab
- Inspector 增加 Actions Tab。
- 选中组件后显示该组件相关动作。
- 支持新增、编辑、删除 action。
- 支持空状态：未选中组件、当前组件暂无动作。

### 基础字段
- actionId
- actionName
- targetItemId
- target
- payload
- confirmRequired
- description

### 确认动作
- confirmRequired 为 true 时，Runtime 侧应显示确认提示或确认占位。
- 危险动作必须有明确标识，但 V1.1.0.0 不做权限系统。

### 工程写回
- 编辑结果写回 ProjectDocument 的 actionModels。
- 保存 `.hy` 后 Runtime 可读取动作定义。

## 不做什么
- 不做完整脚本语言。
- 不做真实设备写入控制。
- 不做安全联锁。
- 不做权限审批。
- 不做复杂工作流引擎。

## 数据模型要求
```json
{
  "id": "action_start_pump_01",
  "targetItemId": "pump_start_button",
  "actionName": "启动 1# 泵",
  "target": "pump_01",
  "payload": {"command": "start"},
  "confirmRequired": true
}
```

## 验收标准
- Designer 可新增至少 1 条 action。
- Designer 可编辑和删除已有 action。
- 保存后的 `.hy` 包含更新后的 actionModels。
- Runtime 加载保存产物后动作入口可见。
- confirmRequired 动作显示确认提示或确认占位。
- 触发动作后至少能输出模拟日志或状态反馈。
- 场景编辑闭环脚本覆盖至少 1 条 action 新增或编辑。
- 不影响 V1.0.0.0 已有样例加载。

## 建议执行模型
- Trae：Actions Tab UI、工程写回、Runtime 入口展示。
- DeepSeek：动作模型边界、风险控制、PR 审查。

## 建议分支
`feature/v1.1-designer-action-ui`
