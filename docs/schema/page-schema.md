# Page Schema

This document describes the first minimal page schema used by Huayan.

本文档描述 Huayan 当前第一版最小页面 schema。

## Required Fields

- `id`
- `title`
- `width`
- `height`
- `background`
- `items`

## 必填字段

- `id`
- `title`
- `width`
- `height`
- `background`
- `items`

## Widget Instance Fields

Each page item currently requires:

- `id`
- `type`
- `x`
- `y`
- `width`
- `height`
- `properties`
- `bindings`
- `actions`

## Binding Shape

The current minimal runtime supports one-way bindings from tag to widget property.

- Short form: `"propertyName": "tagName"`
- Object form: `"propertyName": { "tag": "tagName", "valueType": "number", "fallback": 0 }`

## 绑定结构

当前最小 Runtime 支持从 tag 到控件属性的单向绑定。

- 简写：`"propertyName": "tagName"`
- 对象写法：`"propertyName": { "tag": "tagName", "valueType": "number", "fallback": 0 }`

## Action Shape

The current minimal runtime supports event-driven actions keyed by widget signal name.

- Single action: `"buttonClicked": { "type": "writeTag", "tag": "motor_cmd", "value": true }`
- Action list: `"buttonClicked": [{ ... }, { ... }]`

Supported action types:

- `writeTag`
- `setProperty`
- `switchPage`

## 动作结构

当前最小 Runtime 支持以控件信号名为 key 的事件动作。

- 单动作：`"buttonClicked": { "type": "writeTag", "tag": "motor_cmd", "value": true }`
- 动作列表：`"buttonClicked": [{ ... }, { ... }]`

当前支持的动作类型：

- `writeTag`
- `setProperty`
- `switchPage`

## 组件实例字段

页面中的每个 item 当前要求：

- `id`
- `type`
- `x`
- `y`
- `width`
- `height`
- `properties`
- `bindings`
- `actions`

## Shape

```json
{
  "id": "main",
  "title": "Main Page",
  "width": 1920,
  "height": 1080,
  "background": {
    "color": "#101820"
  },
  "items": [
    {
      "id": "button-1",
      "type": "PushButton",
      "x": 80,
      "y": 60,
      "width": 120,
      "height": 40,
      "properties": {
        "text": "Details"
      },
      "bindings": {},
      "actions": {
        "buttonClicked": {
          "type": "switchPage",
          "pageId": "details"
        }
      }
    }
  ]
}
```

## Implementation

Current C++ models:

- [`pagemodel.h`](/f:/workspace/scada/huayan/shared/core/project/pagemodel.h)
- [`pagemodel.cpp`](/f:/workspace/scada/huayan/shared/core/project/pagemodel.cpp)
- [`widgetinstancemodel.h`](/f:/workspace/scada/huayan/shared/core/project/widgetinstancemodel.h)
- [`widgetinstancemodel.cpp`](/f:/workspace/scada/huayan/shared/core/project/widgetinstancemodel.cpp)

Current JSON schema:

- [`page.schema.json`](/f:/workspace/scada/huayan/schemas/page.schema.json)
