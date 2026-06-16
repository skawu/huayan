# Runtime Page Assembly

This phase introduces the first minimal runtime page assembly path based on `ProjectModel`.

本阶段引入基于 `ProjectModel` 的第一版最小 Runtime 页面装配路径。

## Scope

- Select the runtime page from `projectDocument.entryPageId`.
- Fall back to the first page if the entry page is missing.
- Instantiate widgets from `pages[].items[]`.
- Apply widget geometry and property maps.
- Push initial tag values into widgets that expose `tagName` and `tagValue`.
- Keep widget `tagValue` updated from `tagManager.tagValueChanged`.

## 范围

- 根据 `projectDocument.entryPageId` 选择 Runtime 页面。
- 当入口页不存在时回退到第一页。
- 根据 `pages[].items[]` 实例化控件。
- 应用控件几何信息与属性表。
- 对暴露 `tagName` 和 `tagValue` 的控件注入初始 tag 值。
- 通过 `tagManager.tagValueChanged` 持续更新控件 `tagValue`。

## Design Notes

- Runtime instantiation uses `WidgetMetaRegistry` metadata instead of hardcoding QML paths in the scene.
- The renderer is still page-oriented and read-only.
- No binding execution, action execution, or designer interaction is included in this phase.

## 设计说明

- Runtime 实例化依赖 `WidgetMetaRegistry` 元数据，而不是在场景里硬编码 QML 路径。
- 当前渲染器仍是面向页面的只读装配层。
- 本阶段不包含 binding 执行、action 执行或 Designer 交互逻辑。

## Implementation

- [`RuntimeProjectScene.qml`](/f:/workspace/scada/huayan/runtime/RuntimeProjectScene.qml)
- [`RuntimeShell.qml`](/f:/workspace/scada/huayan/runtime/RuntimeShell.qml)
- [`widgetmetaregistry.cpp`](/f:/workspace/scada/huayan/shared/core/widgets/widgetmetaregistry.cpp)
