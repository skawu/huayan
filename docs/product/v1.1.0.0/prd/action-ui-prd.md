# Huayan SCADA V1.1.0.0 PRD：Designer Action UI（模型驱动版）

目标版本：V1.1.0.0

文档状态：PRD 草案，供负责人审查与研发排期使用。

## 1. 产品定位

Action UI 不是“按钮点击后做什么”的控件行为配置，而是 **事件触发链定义器**。

它定义的是：

```text
trigger event → command/action model → confirmation / payload / target → runtime dispatcher → result / log / state feedback
```

用户在 Designer 中编辑的是工程级事件链，而不是单个按钮的私有行为。

## 2. 背景

Huayan 工程模型已有 actionModels，但 Designer 缺少事件触发链编辑能力。当前用户只能依赖样例 JSON，无法在设计阶段明确动作从哪里触发、目标是谁、是否需要确认、payload 如何描述、Runtime 如何接收。

## 3. 用户场景

用户选中“启动 1# 泵”动作入口，在 Actions Tab 中定义：

```text
Trigger: click
Action: start_pump_01
Target: pump_01
Payload: { command: start }
Confirm: true
```

保存后工程中形成 actionModel。Runtime 加载工程后，点击动作入口会发出结构化事件，由 Runtime action dispatcher 处理，并输出模拟日志或状态反馈。

## 4. 功能范围

### 4.1 事件触发链列表

- Inspector 增加 Actions Tab。
- 选中组件后显示与该组件相关的事件触发链。
- 支持新增、编辑、删除 actionModel。
- 支持空状态：未选中组件、当前组件暂无事件链。

### 4.2 Trigger 定义

- 支持基础触发类型：click。
- 预留 valueChanged、doubleClick、contextMenu 等后续类型。
- Trigger 必须与 targetItemId 绑定。

### 4.3 Action 定义

- 支持 actionId、actionName、description。
- 支持 target、payload、confirmRequired。
- 支持危险动作标记，但 V1.1.0.0 不做权限系统。

### 4.4 Runtime 分发边界

- Runtime 不直接执行真实设备控制。
- Runtime 接收 actionModel 后进入模拟 dispatcher、日志输出或后续服务接口。
- QML 不直接写设备协议。

### 4.5 工程写回

- 编辑结果写回 ProjectDocument.actionModels。
- 保存 `.hy` 后 Runtime 可读取事件触发链。

## 5. 不做什么

- 不做真实设备写入控制。
- 不做安全联锁。
- 不做权限审批。
- 不做完整脚本语言。
- 不做复杂工作流引擎。
- 不做生产级控制闭环。

## 6. 数据模型示例

```json
{
  "id": "action_start_pump_01",
  "trigger": {
    "itemId": "pump_start_button",
    "event": "click"
  },
  "command": {
    "name": "启动 1# 泵",
    "target": "pump_01",
    "payload": { "command": "start" }
  },
  "confirmRequired": true,
  "enabled": true
}
```

## 7. 验收标准

- Designer 可新增至少 1 条事件触发链 actionModel。
- Designer 可编辑和删除已有 actionModel。
- 保存后的 `.hy` 包含 trigger、command、target、payload 和 confirmRequired。
- Runtime 加载保存产物后动作入口可见。
- confirmRequired 动作显示确认提示或确认占位。
- 触发动作后至少输出结构化模拟日志或状态反馈。
- Action UI 不把行为写死在按钮 QML 内。
- 场景编辑闭环脚本覆盖至少 1 条 action 新增或编辑。
- 不影响 V1.0.0.0 已有样例加载。

## 8. 建议执行模型

- Trae：实现 Actions Tab、事件链编辑、工程写回、Runtime 入口展示。
- DeepSeek：审查事件链模型、控制边界和 PR 质量。

## 9. 建议分支

`feature/v1.1-designer-action-ui`
