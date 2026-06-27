# Designer 资产目录消费接口规范

## 1. 背景

Huayan 已经具备工业应用资产体系的最小垂直切片，包括资产 schema、领域模型、应用层注册/校验、Runtime 解析、工业资产资源和 smoke test。

Designer 侧已经新增 `DesignerAssetCatalog.js`，用于提供 QML 可直接消费的资产目录快照。本文档定义 Designer 后续消费该目录时的接口边界，避免界面原型、界面开发和资产体系三条线互相覆盖。

## 2. 分工边界

### 2.1 资产体系线

资产体系线负责：

- 资产 schema
- 工业资产 JSON 资源
- 领域模型与应用模型
- Runtime 资产解析边界
- Designer 资产目录 provider
- 工程语义字段和验收标准

主要维护范围：

```text
schemas/assets/
assets/resources/industrial-assets/
src/domain/include/huayan/domain/assets/
src/application/include/huayan/application/assets/
src/runtime/include/huayan/runtime/assets/
tests/assets/
apps/designer/qml/app/DesignerAssetCatalog.js
apps/designer/qml/app/DesignerAssetTemplateFactory.js
apps/designer/qml/app/DesignerAssetProjectCreator.js
```

### 2.2 界面开发线

界面开发线负责把资产目录消费到 QML 界面中，包括模板选择、组件库展示、拖拽和工程保存。

主要维护范围：

```text
apps/designer/qml/dialogs/NewProjectDialog.qml
apps/designer/qml/components/ComponentLibraryPanel.qml
apps/designer/qml/components/
apps/designer/qml/app/HyDesignerWindow.qml
apps/runtime/qml/
apps/common/qml/
```

`HyDesignerWindow.qml` 文件较大，只允许小范围接线，不建议整体重构。

### 2.3 界面原型设计线

界面原型设计线负责视觉原型、页面结构、交互说明和视觉基线。

主要维护范围：

```text
docs/06-design/
docs/06-design/visual-baseline/
docs/06-design/prototype/
docs/06-design/ui-guidelines/
```

资产体系线和界面开发线不应把视觉基线图片、manifest 或原型稿混入功能 PR。

## 3. 共享本地工程保护规则

由于资产体系线和界面原型设计线可能共用同一个本地 coding agent 和同一个本地工程，执行任何本地任务前必须先检查：

```bash
git status
git branch --show-current
git diff --name-only
git log --oneline -5
```

如果当前分支属于界面原型设计分支，或者存在 `docs/06-design/visual-baseline/` 下的未提交改动，必须立即停止，不得继续修改。

禁止在共享本地工程中执行以下全局破坏性命令：

```bash
git reset --hard
git clean -fd
git checkout .
git restore .
git branch -D <other-branch>
git push --force
```

如确需 force push，只允许对当前任务分支使用：

```bash
git push --force-with-lease origin <current-task-branch>
```

## 4. DesignerAssetCatalog 快照结构

`DesignerAssetCatalog.snapshot()` 返回结构如下：

```js
{
    templates: [],
    kits: [],
    components: []
}
```

### 4.1 templates

模板项建议字段：

```js
{
    id: "template.pump-station.overview",
    assetId: "template.pump-station.overview",
    key: "overview-p0",
    templateType: "overview-p0",
    name: "泵站监控总览模板",
    label: "泵站监控总览模板",
    shortLabel: "泵站总览",
    industry: "煤矿",
    scenario: "泵站监控",
    description: "包含泵设备、压力/流量指标、告警和趋势入口的工业模板。",
    requiredKits: ["kit.pump-station.monitoring"],
    source: "builtin-industrial-assets"
}
```

Designer 使用要求：

- `id` / `assetId` 用于保存工程资产来源。
- `key` / `templateType` 用于兼容现有模板入口。
- `requiredKits` 用于生成工程启用套件。
- 不要仅根据 `overview-p0` 判断是否生成泵站 starter items，应优先判断 `assetId === "template.pump-station.overview"`。

### 4.2 kits

套件项建议字段：

```js
{
    id: "kit.pump-station.monitoring",
    assetId: "kit.pump-station.monitoring",
    name: "泵站监控套件",
    scenario: "泵站监控",
    description: "泵、指标卡片、运行/故障/压力/流量变量模板。",
    source: "builtin-industrial-assets"
}
```

Designer 使用要求：

- 在新建工程对话框中展示可用业务套件。
- 在工程文档中保存启用的套件 ID。
- 后续用于展开测点模板、告警规则和趋势配置。

### 4.3 components

组件项建议字段：

```js
{
    id: "component.industrial.pump",
    assetId: "component.industrial.pump",
    type: "IndustrialPump",
    name: "工业泵",
    displayName: "工业泵",
    category: "设备组件",
    description: "用于泵站、排水、供液等场景的泵设备组件，支持运行、故障和启停动作。",
    defaultSize: { width: 220, height: 150 },
    runtimeEntryUri: "qrc:/huayan/runtime/components/IndustrialPumpRuntime.qml",
    designerEntryUri: "qrc:/huayan/designer/components/IndustrialPumpPreview.qml",
    fromAssetCatalog: true,
    source: "builtin-industrial-assets"
}
```

Designer 使用要求：

- 组件库优先展示 `displayName || name || type`。
- 拖拽时必须保留 `assetId` 和 `type`。
- 默认宽高优先使用 `defaultSize`。
- `runtimeEntryUri` 和 `designerEntryUri` 当前只作为 URI 字符串保存，不在 domain/application 层直接加载 QML。

## 5. NewProjectDialog 接入规范

`NewProjectDialog.qml` 已有资产目录注入点：

```qml
property var assetCatalog: ({ templates: [], kits: [], components: [] })
```

后续接入建议：

```qml
import "../app/DesignerAssetCatalog.js" as DesignerAssetCatalog

property var assetCatalog: DesignerAssetCatalog.snapshot()
```

创建工程时 request 应至少包含：

```js
{
    name: "矿用生产集控原型",
    author: "",
    description: "",
    version: "0.4.0-assets",
    templateKey: "overview-p0",
    templateAssetId: "template.pump-station.overview",
    enabledKits: ["kit.pump-station.monitoring"],
    template: selectedTemplate
}
```

验收要求：

- 模板列表来自 `assetCatalog.templates`。
- 套件列表来自 `assetCatalog.kits`。
- 选择泵站模板时，工程 request 带有 `templateAssetId`。
- 普通 `overview-p0` 不应误生成泵站 starter items。

## 6. ComponentLibraryPanel 接入规范

`ComponentLibraryPanel.qml` 已有资产组件注入点：

```qml
property var assetComponents: []
```

后续接入建议：

```qml
import "../app/DesignerAssetCatalog.js" as DesignerAssetCatalog

property var assetCatalogSnapshot: DesignerAssetCatalog.snapshot()

ComponentLibraryPanel {
    assetComponents: assetCatalogSnapshot.components
}
```

组件库拖拽时 `widgetInfo` 应保留：

```js
{
    id: "component.industrial.pump",
    assetId: "component.industrial.pump",
    type: "IndustrialPump",
    displayName: "工业泵",
    category: "设备组件",
    defaultSize: { width: 220, height: 150 },
    fromAssetCatalog: true,
    runtimeEntryUri: "qrc:/huayan/runtime/components/IndustrialPumpRuntime.qml",
    designerEntryUri: "qrc:/huayan/designer/components/IndustrialPumpPreview.qml"
}
```

验收要求：

- 组件库能显示“工业泵”和“工业指标卡片”。
- 资产组件带有 `ASSET` 或等价标记。
- 拖拽到画布后的 item 保留 `assetId`、`type`、`properties`。
- 不复制一套新的组件目录硬编码。

## 7. ProjectDocument 保存规范

后续保存工程时应逐步保留以下字段：

```js
{
    assetTemplateId: "template.pump-station.overview",
    enabledKits: ["kit.pump-station.monitoring"],
    pages: [
        {
            id: "page-pump-station-overview",
            assetTemplateId: "template.pump-station.overview",
            items: [
                {
                    id: "asset-pump-01",
                    assetId: "component.industrial.pump",
                    type: "IndustrialPump",
                    properties: {},
                    bindingModels: [],
                    actionModels: []
                }
            ]
        }
    ]
}
```

保存要求：

- `assetTemplateId` 标识工程来自哪个模板。
- `enabledKits` 标识工程启用了哪些业务套件。
- item 级别保存 `assetId` 和 `type`。
- 绑定、动作、告警、趋势后续作为工程模型逐步补齐。

## 8. Runtime 后续识别规范

Runtime 后续应优先按以下顺序识别组件：

1. `assetId`
2. `type`
3. 兼容旧 widget id / widget type

Runtime 不应直接依赖 Designer 面板结构。Designer 保存 ProjectDocument，Runtime 消费 ProjectDocument。

## 9. PR 拆分建议

后续 PR 建议拆分为：

```text
PR 1：NewProjectDialog 消费 DesignerAssetCatalog.snapshot()
PR 2：ComponentLibraryPanel 消费 DesignerAssetCatalog.snapshot().components
PR 3：拖拽 item 保留 assetId / fromAssetCatalog
PR 4：ProjectDocument 保存 assetTemplateId / enabledKits / assetId
PR 5：Runtime 识别 assetId / type
```

每个 PR 都必须单主题，不得混入：

- 视觉基线图片
- 原型设计文档
- Runtime 大改
- services/hy-* 改动
- MQTT / Modbus / 数据库依赖

## 10. 当前验收清单

资产目录消费闭环完成后，至少应满足：

- 新建工程模板列表来自统一资产目录。
- 泵站模板仍能生成压力卡片、流量卡片、工业泵三个 starter items。
- 普通 `overview-p0` 不误生成泵站 starter items。
- 组件库能看到工业泵、工业指标卡片。
- 拖拽生成的 item 保留 `assetId`。
- 工程保存后保留 `assetTemplateId` 和 `enabledKits`。
- PR diff 不包含 `docs/06-design/visual-baseline/`。
