# Widget Meta And Factory

This phase introduces a minimal widget metadata registry and widget factory for the new project model.

本阶段为新的工程模型引入最小化的控件元数据注册表与控件工厂。

## Purpose

- Keep `WidgetInstanceModel.type` stable and explicit.
- Centralize the mapping from widget type to QML module and type name.
- Provide one place for default size, default properties, and property schema hints.
- Generate new widget instances without relying on legacy editor-only creation logic.

## 目的

- 让 `WidgetInstanceModel.type` 保持稳定且明确。
- 集中维护控件类型到 QML 模块与类型名的映射。
- 为默认尺寸、默认属性和属性 schema 提供单一来源。
- 在不依赖旧版 Editor 私有创建逻辑的前提下生成新控件实例。

## Current Scope

- `WidgetMetaRegistry` registers the first built-in widgets used by existing QML plugins.
- `WidgetFactory` exposes available widget metadata, single widget metadata lookup, and default widget instance creation.
- Designer and Runtime both expose `widgetFactory` to QML.

## 当前范围

- `WidgetMetaRegistry` 注册当前已有 QML 插件里使用到的第一批内建控件。
- `WidgetFactory` 暴露可用控件元数据、单个控件元数据查询以及默认控件实例创建。
- Designer 与 Runtime 都向 QML 暴露 `widgetFactory`。

## Not In Scope Yet

- Actual runtime widget rendering from `ProjectModel`
- Property inspector generation
- Binding execution
- Action execution
- Designer canvas interaction refactor

## 当前未覆盖

- 基于 `ProjectModel` 的实际 Runtime 控件渲染
- 属性面板自动生成
- Binding 执行
- Action 执行
- Designer 画布交互重构

## Implementation

- [`widgetmeta.h`](/f:/workspace/scada/huayan/shared/core/widgets/widgetmeta.h)
- [`widgetmetaregistry.h`](/f:/workspace/scada/huayan/shared/core/widgets/widgetmetaregistry.h)
- [`widgetfactory.h`](/f:/workspace/scada/huayan/shared/core/widgets/widgetfactory.h)
- [`designer_entry.cpp`](/f:/workspace/scada/huayan/designer/src/designer_entry.cpp)
- [`main.cpp`](/f:/workspace/scada/huayan/runtime/src/main.cpp)
