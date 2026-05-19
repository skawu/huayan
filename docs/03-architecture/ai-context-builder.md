# AI ContextBuilder 与工程上下文打包规范

> Status: planning
> Maintainer: Project Owner
> Last updated: 2026-05-19
> 关联：#322

## 概述

AI ContextBuilder 负责将 Huayan 工程模型（ProjectDocument）打包为 LLM 可理解的上下文。它为 AI Provider Gateway 提供结构化输入，使大模型能够理解工程结构、数据流和业务逻辑。

本规范仅定义上下文打包格式和边界，不包含真实上下文构建实现。

## 设计原则

1. **可理解** — 上下文格式应使 LLM 能直接理解工程结构与语义。
2. **轻量** — 只包含 LLM 推理必需的信息，不过度展开内部实现细节。
3. **版本可控** — 上下文包含工程版本标记，LLM 可根据版本调整理解方式。
4. **审计可追溯** — 每次上下文构建记录包含工程 ID、时间戳、上下文摘要。

## 上下文结构

### ContextPackage

| 字段 | 类型 | 必需 | 说明 |
|------|------|------|------|
| schemaVersion | string | ✅ | 上下文格式版本（如 `1.0.0`） |
| project | ProjectSummary | ✅ | 工程摘要信息 |
| tags | TagDef[] | | 工程标签定义列表 |
| pages | PageSummary[] | | 页面摘要列表 |
| dataSources | DataSourceSummary[] | | 数据源摘要列表 |
| systemPrompt | string | | AI 系统提示词模板 |
| userQuery | string | | 用户当前问题或任务描述 |

### ProjectSummary

| 字段 | 类型 | 必需 | 说明 |
|------|------|------|------|
| projectId | string | ✅ | 工程 ID |
| name | string | ✅ | 工程名称 |
| schemaVersion | string | ✅ | 工程 schema 版本 |
| tagCount | int | | 标签数量 |
| pageCount | int | | 页面数量 |
| dataSourceCount | int | | 数据源数量 |

### TagDef

| 字段 | 类型 | 必需 | 说明 |
|------|------|------|------|
| name | string | ✅ | tag 名称 |
| dataType | string | ✅ | 数据类型 |
| description | string | | tag 描述 |
| currentValue | string | | 当前值（可选，来自 RuntimeDataBridge） |

### PageSummary

| 字段 | 类型 | 必需 | 说明 |
|------|------|------|------|
| id | string | ✅ | 页面 ID |
| title | string | ✅ | 页面标题 |
| itemCount | int | | 页面内组件数量 |
| actionModelCount | int | | 动作模型数量 |
| bindingModelCount | int | | 绑定模型数量 |

### BindingSummary

提供绑定模型的摘要，供 AI 理解 DataFlow：

| 字段 | 类型 | 必需 | 说明 |
|------|------|------|------|
| id | string | ✅ | 绑定 ID |
| sourceType | string | ✅ | 绑定源类型（`tag` / `expression`） |
| sourceRef | string | | 绑定源引用（如 tag 名称） |
| sourcePath | string | | 绑定源路径（如 `value`） |
| targetProperty | string | ✅ | 目标 UI 属性 |
| fallbackValue | string | | fallback 值 |
| pageId | string | | 所在页面 ID |
| itemId | string | | 所在组件 ID |

### ActionSummary

提供动作模型的摘要，供 AI 理解 EventFlow：

| 字段 | 类型 | 必需 | 说明 |
|------|------|------|------|
| id | string | ✅ | 动作 ID |
| trigger | string | ✅ | 触发事件（`click` / `change`） |
| type | string | ✅ | 动作类型（`setValue` / `navigate` / `emitEvent`） |
| targetRef | string | | 动作目标 |
| valueOrPayload | string | | 动作参数摘要 |
| pageId | string | | 所在页面 ID |
| itemId | string | | 所在组件 ID |

### DataSourceSummary

| 字段 | 类型 | 必需 | 说明 |
|------|------|------|------|
| id | string | ✅ | 数据源 ID |
| type | string | ✅ | 数据源类型（static / mock / modbusTcp） |
| name | string | | 数据源名称 |
| tagMappingCount | int | | 点位映射数量 |

### 截断规则

当 BindingSummary / ActionSummary 数量较大时，按以下规则截断：

- **上限**：每 page 最多输出前 20 个 binding / 10 个 action。超出部分记为 `+N more`。
- **完整路径**：sourceRef 和 targetProperty 必须完整输出，不截断。
- **优先保留**：有 fallbackValue、非 enabled=false 的绑定和动作优先输出。
- **省略说明**：description / 注释字段在总量超出上限时可省略。

## 示例

```json
{
  "schemaVersion": "1.0.0",
  "project": {
    "projectId": "minimal-demo",
    "name": "Runtime Minimal Demo",
    "schemaVersion": "1.0.0",
    "tagCount": 3,
    "pageCount": 1,
    "dataSourceCount": 0
  },
  "tags": [
    { "name": "temperature", "dataType": "double", "description": "温度模拟值", "currentValue": "23.5" },
    { "name": "pressure", "dataType": "double", "description": "压力模拟值", "currentValue": "0.8" },
    { "name": "motor_status", "dataType": "string", "description": "电机状态", "currentValue": "运行" }
  ],
  "pages": [
    {
      "id": "page-main",
      "title": "Minimal Demo",
      "itemCount": 3,
      "actionModelCount": 0,
      "bindingModelCount": 3,
      "bindings": [
        { "id": "bind-temp", "sourceType": "tag", "sourceRef": "temperature", "targetProperty": "value" },
        { "id": "bind-pressure", "sourceType": "tag", "sourceRef": "pressure", "targetProperty": "value" },
        { "id": "bind-motor", "sourceType": "tag", "sourceRef": "motor_status", "targetProperty": "status" }
      ]
    }
  ],
  "systemPrompt": "你是一位 Huayan 工程助手。请根据以下工程上下文回答用户问题。",
  "userQuery": "请为此工程添加一个压力报警页面"
}
```

## 上下文打包流程

```text
ProjectDocument (.hy)
       ↓
ContextBuilder
       ↓
  ┌───────────────┐
  │ ContextPackage │
  │   - project    │
  │   - tags       │────→ Provider Gateway → LLM
  │   - pages      │
  │   - dataSources│
  │   - prompt     │
  └───────────────┘
```

1. 读取 ProjectDocument 文件或 RuntimeDataBridge 快照
2. 提取工程结构摘要（projectId, name, schemaVersion）
3. 提取标签定义与当前值
4. 提取页面结构与模型元数据
5. 组装 ContextPackage 并传递给 Provider Gateway

## 与 Provider Gateway 的关系

ContextBuilder 打包上下文，Provider Gateway 调用 LLM。两组件通过 ContextPackage 契约协作。

```text
ContextBuilder → ContextPackage → Provider Gateway → LLM
```

## 当前状态

- 设计文档：✅ 本文件
- 上下文打包逻辑：未实现
- ProjectDocument 解析适配：未实现

## 不做范围

- 不实现真实 ContextBuilder 逻辑
- 不直接调用 LLM
- 不过度展开 Runtime 内部状态
- 不包含 RuntimeDataBridge 的实时订阅数据
