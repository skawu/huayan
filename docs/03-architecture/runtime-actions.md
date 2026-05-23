# Runtime Actions

This phase introduces the first minimal runtime action executor.

本阶段引入了第一版最小 Runtime 动作执行器。

## Scope

- Register actions during runtime widget creation
- Execute actions by widget signal name
- Support three action types:
  - `writeTag`
  - `setProperty`
  - `switchPage`

## 范围

- 在 Runtime 控件创建时注册动作
- 按控件信号名执行动作
- 支持三类动作：
  - `writeTag`
  - `setProperty`
  - `switchPage`

## Current Contract

- `actions` uses signal name as the object key
- Each signal key can map to one action object or an array of action objects
- `writeTag` may use a fixed `value` or `useSignalValue`
- `setProperty` targets a widget id already created in the current page
- `switchPage` selects a page id from the loaded project

## 当前约束

- `actions` 以信号名作为对象 key
- 每个信号 key 可以映射单个动作对象或动作数组
- `writeTag` 可以使用固定 `value` 或 `useSignalValue`
- `setProperty` 只面向当前页面里已经创建的控件 id
- `switchPage` 只在已加载工程的页面 id 范围内切换

## Implementation

- [`RuntimeProjectScene.qml`](/f:/workspace/scada/huayan/runtime/RuntimeProjectScene.qml)
- [`page.schema.json`](/f:/workspace/scada/huayan/schemas/page.schema.json)
- [`page-schema.md`](/f:/workspace/scada/huayan/docs/schema/page-schema.md)
