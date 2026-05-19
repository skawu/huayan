# AI ToolRegistry 与工程模型工具调用边界

> Status: planning
> Maintainer: Project Owner
> Last updated: 2026-05-19
> 关联：#323

## 概述

AI ToolRegistry 定义 Huayan AI 工程助手可调用的工具（Tools）集合和调用边界。每个工具对应一个受控的工程操作，Agent 通过 JSON function calling 格式发起工具调用请求，Runtime 执行后返回结果。

本规范仅定义工具注册机制和工具签名，不包含真实工具调用实现。

## 设计原则

1. **受控调用** — Agent 不能直接执行任意代码或修改工程文件。所有操作必须通过注册的工具执行。
2. **可审计** — 每次工具调用记录工具名称、参数、调用者和结果。
3. **可撤销** — 工具调用结果在被人工确认前应视为草案，支持回退。
4. **无破坏性** — 工具不得直接修改运行中的 Runtime 控制闭环。
5. **先应用后校验** — modelDraft envelope 不是 ProjectDocument，必须先 apply 到工程副本，再校验 applied ProjectDocument。

## 工具定义

### Tool

| 字段 | 类型 | 必需 | 说明 |
|------|------|------|------|
| name | string | ✅ | 工具名称，function calling 用 |
| description | string | ✅ | 工具描述，供 LLM 理解用途 |
| parameters | JSON Schema | ✅ | 参数 JSON Schema |
| handler | string | | 处理器标识（实现时注册） |
| returnType | string | | 返回类型：`modelDraft` / `validationReport` / `info` |

## 工具列表

### 1. read_project

读取工程摘要信息。

```json
{
  "name": "read_project",
  "description": "读取当前工程的摘要信息，包括标签、页面、数据源列表",
  "parameters": {
    "type": "object",
    "properties": {
      "includeTagValues": { "type": "boolean", "description": "是否包含 tag 当前值", "default": false }
    }
  },
  "returnType": "info"
}
```

### 2. add_tag

向工程添加一个新的 tag 定义。

```json
{
  "name": "add_tag",
  "description": "向工程添加一个新的 tag 定义",
  "parameters": {
    "type": "object",
    "required": ["name", "dataType"],
    "properties": {
      "name": { "type": "string", "description": "tag 名称" },
      "dataType": { "type": "string", "enum": ["double", "int", "string", "bool"] },
      "description": { "type": "string", "description": "tag 描述" },
      "initialValue": { "type": "string", "description": "初始值" }
    }
  },
  "returnType": "modelDraft"
}
```

### 3. add_page

向工程添加一个新页面。工具返回 modelDraft，需 apply 到工程副本并通过 schema 校验后，才能人工确认生效。

```json
{
  "name": "add_page",
  "description": "向工程添加一个新页面。返回 modelDraft 草案，需 apply 到工程副本、校验 applied ProjectDocument 并人工确认",
  "parameters": {
    "type": "object",
    "required": ["id", "title"],
    "properties": {
      "id": { "type": "string", "description": "页面 ID，需符合页面命名规范" },
      "title": { "type": "string", "description": "页面标题" },
      "width": { "type": "integer", "description": "页面宽度（px），未传入时由 handler 生成默认值 1280", "default": 1280 },
      "height": { "type": "integer", "description": "页面高度（px），未传入时由 handler 生成默认值 720", "default": 720 },
      "background": { "type": "object", "description": "页面背景配置，未传入时由 handler 生成默认值", "default": { "color": "#1a1a2e" } },
      "items": { "type": "array", "description": "页面组件数组，未传入时由 handler 生成空数组 []", "default": [] },
      "layoutColumns": { "type": "integer", "description": "列数，仅作为布局建议，不属于当前 page schema 必需字段", "default": 2 }
    }
  },
  "returnType": "modelDraft"
}
```

add_page 的输入只强制要求 `id` / `title`。handler 生成的 page draft 必须包含当前 page schema 所需字段：`id`、`title`、`width`、`height`、`background`、`items`。其中 `width`、`height`、`background`、`items` 可以由 handler 使用确定性默认值补齐。

### 4. add_widget

向页面添加一个组件。

```json
{
  "name": "add_widget",
  "description": "向指定页面添加一个工业组件",
  "parameters": {
    "type": "object",
    "required": ["pageId", "widgetType"],
    "properties": {
      "pageId": { "type": "string", "description": "目标页面 ID" },
      "widgetType": { "type": "string", "enum": ["IndustrialMetricCard", "IndustrialStatusCard"] },
      "properties": { "type": "object", "description": "组件属性" },
      "boundTagName": { "type": "string", "description": "绑定的 tag 名称" }
    }
  },
  "returnType": "modelDraft"
}
```

### 5. validate_project

校验应用草案后的候选工程是否符合 ProjectDocument / ProjectModel schema。

```json
{
  "name": "validate_project",
  "description": "校验 applied ProjectDocument 的 schema 合规性，返回校验报告；不直接校验 raw modelDraft envelope",
  "parameters": {
    "type": "object",
    "properties": {
      "candidateProjectRef": { "type": "string", "description": "工程副本或候选 ProjectDocument 引用" },
      "strictMode": { "type": "boolean", "description": "严格模式", "default": false }
    }
  },
  "returnType": "validationReport"
}
```

## 工具调用流程

```text
LLM → ToolRegistry → function calling → handler → modelDraft / result
                       ↓
                    apply to project copy
                       ↓
                    validate applied ProjectDocument
                       ↓
                    diff preview + human confirmation
```

1. Agent 识别需要执行的工程操作。
2. Agent 根据 ToolRegistry 中的工具定义生成 function_call。
3. ToolRegistry 校验参数。
4. handler 生成 modelDraft 或结构化结果。
5. modelDraft apply 到工程副本。
6. validate_project 校验 applied ProjectDocument。
7. 生成 diff 预览。
8. 人工确认后才写入工程文件。

## 安全边界

1. **无任意代码执行** — handler 只能操作注册的工具逻辑，不能执行任意 shell / script。
2. **无直接文件修改** — 工具生成 modelDraft，需人工确认后才写入实际工程文件。
3. **无 Runtime 控制** — 不得影响正在运行的 Runtime 数据流或 EventFlow。
4. **无网络外联** — 工具不得主动发起 HTTP 请求（Provider Gateway 是唯一的网络出口）。
5. **速率限制** — 每轮对话最多允许 N 次工具调用（N 由配置决定）。

## modelDraft 处理流程

工具返回 `modelDraft` 类型的结果时，按以下流程处理：

1. Agent 生成工程模型片段（JSON）
2. modelDraft **apply 到工程副本**（不是直接写入当前工程文件）
3. schema 校验器校验 **applied ProjectDocument** 的格式合规性
4. 生成 diff 预览（AI 建议 vs 当前工程）
5. modelDraft 暂存入 Runnable 工作区
6. **人工确认** — 工程师审查 diff / JSON 后确认或拒绝
7. 人工确认通过后，modelDraft 合并到工程文件

> 注意：modelDraft envelope 本身不是 ProjectDocument，不能直接拿去校验 schema。
> 必须先 apply 到工程副本再校验 applied ProjectDocument。apply 失败或校验不通过时，工具应返回错误信息和未修改的工程状态。

## 与 Provider Gateway / ContextBuilder 的关系

```text
ContextBuilder → Provider Gateway → LLM
                                       ↓
                                  ToolRegistry (function calling)
                                       ↓
                                  handler → modelDraft / result
                                       ↓
                                  apply → validate → diff → confirm
```

## 当前状态

- 设计文档：✅ 本文件
- 工具注册机制：未实现
- JSON Schema 校验：未实现
- 工具 handler：未实现

## 不做范围

- 不实现真实工具 handler
- 不接入 LLM function calling
- 不提供任意代码执行能力
- 不修改 Runtime 控制闭环
