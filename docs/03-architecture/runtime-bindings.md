# Runtime Bindings

This phase introduces the first minimal runtime binding executor.

本阶段引入了第一版最小 Runtime 绑定执行器。

## Scope

- One-way binding from tag to widget property
- Binding registration during runtime widget creation
- Initial property update from current tag value
- Property update on `tagManager.tagValueChanged`
- Support for two binding forms:
  - `"propertyName": "tagName"`
  - `"propertyName": { "tag": "tagName", "valueType": "number", "fallback": 0 }`

## 范围

- 从 tag 到控件属性的单向绑定
- 在 Runtime 控件创建时注册绑定
- 使用当前 tag 值进行初始属性更新
- 在 `tagManager.tagValueChanged` 时更新属性
- 支持两种绑定写法：
  - `"propertyName": "tagName"`
  - `"propertyName": { "tag": "tagName", "valueType": "number", "fallback": 0 }`

## Current Limits

- No expressions
- No multi-source bindings
- No write-back to tags
- No action execution

## 当前限制

- 不支持表达式
- 不支持多源绑定
- 不支持回写 tag
- 不支持 action 执行

## Implementation

- [`RuntimeProjectScene.qml`](/f:/workspace/scada/huayan/runtime/RuntimeProjectScene.qml)
- [`page-schema.md`](/f:/workspace/scada/huayan/docs/schema/page-schema.md)
- [`page.schema.json`](/f:/workspace/scada/huayan/schemas/page.schema.json)
