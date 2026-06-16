# Designer Project Model Alignment

This phase aligns the active Designer save and load path with the new shared project model.

本阶段将当前 Designer 保存与加载链路对齐到新的共享工程模型。

## Scope

- Designer library entries now use widget types recognized by `WidgetFactory`.
- New components are created through `widgetFactory.createWidget(...)`.
- Page state is stored as `PageModel`-shaped objects.
- Saved documents use the shared `ProjectModel` shape.
- Loaded documents are read back into the designer canvas without using the legacy custom format.

## 范围

- Designer 组件库条目改为使用 `WidgetFactory` 可识别的控件类型。
- 新增控件通过 `widgetFactory.createWidget(...)` 创建。
- 页面状态按 `PageModel` 结构保存。
- 工程保存时使用共享 `ProjectModel` 结构。
- 工程打开时不再依赖旧的自定义文档格式。

## Current Limits

- The designer canvas is still a simplified visual shell, not a real widget renderer.
- Property editing is still limited to the current lightweight inspector.
- Binding and action authoring UI are not implemented yet.

## 当前限制

- Designer 画布仍是简化的视觉外壳，不是真正的控件渲染器。
- 属性编辑仍停留在当前轻量 inspector。
- 绑定与动作编辑 UI 尚未实现。

## Implementation

- [`DesignerShell.qml`](/f:/workspace/scada/huayan/src/DesignerShell.qml)
- [`projectdocumentcontroller.cpp`](/f:/workspace/scada/huayan/designer/src/projectdocumentcontroller.cpp)
- [`widgetfactory.cpp`](/f:/workspace/scada/huayan/shared/core/widgets/widgetfactory.cpp)
