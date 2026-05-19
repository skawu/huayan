# ActionModel 最小 schema 闭环

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-19
> 关联：#148、#150、#271

## 模型定位

ActionModel 是 ProjectDocument 中定义页面交互行为的模型。每个 ActionModel 描述一个用户操作（如点击按钮）触发的响应动作。

ActionModel 不包含动作执行逻辑，只包含动作描述。动作执行由 ActionExecutor 负责。

## 最小字段

| 字段 | 类型 | 必需 | 说明 |
|------|------|------|------|
| id | string | ✅ | 动作唯一标识 |
| trigger | string | ✅ | 触发事件：`click` / `change` |
| type | string | ✅ | 动作类型：`setValue` / `navigate` / `emitEvent` |
| targetRef | string | | 动作目标（tag name / page id / page name） |
| parameters | object | | 动作参数，与 type 相关 |
| enabled | bool | | 是否启用，默认 true |

## 触发事件定义

| 触发事件 | 说明 | 适用场景 |
|----------|------|----------|
| click | 用户点击/按下 | 按钮、开关、图标 |
| change | 值变化时触发 | 输入框、滑块、下拉框 |

## 动作类型定义

### setValue

向指定 tag 写入值。

```json
{
  "id": "action-start-motor",
  "trigger": "click",
  "type": "setValue",
  "targetRef": "motor_status",
  "parameters": {
    "value": "运行"
  }
}
```

### navigate

切换到指定页面。

```json
{
  "id": "action-go-to-pump",
  "trigger": "click",
  "type": "navigate",
  "targetRef": "page-pump-monitor",
  "parameters": {}
}
```

### emitEvent

触发一个结构化事件。当无事件总线时，Runtime 记录结构化日志。

```json
{
  "id": "action-alarm-ack",
  "trigger": "click",
  "type": "emitEvent",
  "targetRef": "",
  "parameters": {
    "eventType": "alarm.acknowledge",
    "payload": { "alarmId": "ALM-001", "operator": "system" }
  }
}
```

## 在 ProjectDocument 中的位置

ActionModel 位于页面 item 的 `actionModels` 字段中。完整示例：

```json
{
  "schemaVersion": "1.0.0",
  "projectId": "minimal-demo",
  "pages": [
    {
      "id": "page-main",
      "items": [
        {
          "id": "btn-start-motor",
          "type": "HyButton",
          "properties": { "text": "启动电机" },
          "actionModels": [
            {
              "id": "action-start-motor",
              "trigger": "click",
              "type": "setValue",
              "targetRef": "motor_status",
              "parameters": { "value": "运行" },
              "enabled": true
            }
          ]
        }
      ]
    }
  ]
}
```

## 与 #271 的关系

#271 的 minimal-demo.hy 工程仅包含 DataFlow（bindingModels），不包含 EventFlow（actionModels）。本架构文档定义后在 Runtime 侧增加 ActionModel 消费入口即可启用事件联动。

## 数据流关系

```
QML Item → actionModels → ActionDispatcher → ActionExecutor
                                                   ↓
                                        ┌─────────┬──────────┐
                                        ↓         ↓          ↓
                                   setValue   navigate   emitEvent
                                 (write tag) (switch   (structured
                                               page)    log/event)
```

## 当前实现状态

- C++ 类 `ActionModel`：已实现（shared/core/project/actionmodel.h/cpp）
- C++ 类 `ActionExecutor`：已实现（shared/core/services/impl/actionexecutor.h/cpp）
- emitEvent：当前记录结构化日志，无事件总线
- 单元测试：test_actionexecutor（6 用例）

## 与 #150 的关系

#150 Runtime ActionDispatcher 最小闭环将消费 actionModels 并调用 ActionExecutor 执行动作。当前 #148 仅定义 schema 和字段，不实现 Runtime 入口。
