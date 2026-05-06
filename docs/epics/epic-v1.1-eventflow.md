# Epic：V1.1.0.0 EventFlow 最小闭环

## 1. Epic 目标

建立 Huayan V1.1.0.0 的 EventFlow 最小闭环。

EventFlow 不是按钮行为配置，而是工程模型中的事件触发链：

```text
TriggerEvent → ActionModel → RuntimeDispatcher → Result / Log / State Feedback
```

## 2. 产品价值

- 让 Designer 编辑的是事件链模型，而不是按钮私有逻辑。
- 让 Runtime 统一处理动作分发、确认、日志和反馈。
- 为权限审计、AlarmState 确认、ServiceGraph 运行模型打基础。

## 3. 范围

P0：

- Action UI 以 EventFlow 方式呈现。
- 支持 trigger、command、payload、confirmRequired。
- 写回 ProjectDocument / `.hy`。
- Runtime 通过 ActionExecutor 或 dispatcher 处理结构化事件。

P1：

- 结果反馈和结构化日志。
- 危险动作标识。
- 与 AlarmState acknowledge 的最小联动。

不做：

- 真实设备写入控制。
- 安全联锁。
- 权限审批。
- 复杂工作流引擎。

## 4. 依赖

- ProjectDocument.actionModels。
- ActionExecutor。
- RuntimeDataBridge。
- shared QML components。

## 5. Owner 建议

- PM Owner：定义 EventFlow 边界和不做范围。
- Trae Owner：实现 Action UI、ActionExecutor 接线和 Runtime 反馈。
- DeepSeek Owner：审查事件链模型、安全边界和 PR 质量。

## 6. 验收标准

- 至少创建 1 条 EventFlow。
- 保存后 `.hy` 包含 trigger、command、payload、confirmRequired。
- Runtime 可触发结构化事件并输出日志或反馈。
- Action UI 不把行为写死在按钮 QML 内。
- CI success。
- 涉及 GUI 的 PR 需宿主机 Designer / Runtime 验收。
