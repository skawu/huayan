# assets 体系专项审查：工业素材入库边界

> Status: review-draft  
> Scope: Huayan `assets/` 体系、工业素材入库边界、PR #842 路径纠偏  
> Created: 2026-07-01

## 1. 审查背景

在推进 Huayan 工业素材包 v0.4 时，曾多次在未完整理解现有 `assets/` 体系的情况下直接判断目录位置，导致以下问题：

1. 误认为根目录下不能直接新增 `assets` 路径；
2. 只读取 `assets/primitives/industrial-assets/README.md` 就判断所有组件都应放入 `components/conveyor/`；
3. 没有完整检查 `assets/CATALOG.md`、`resources.qrc`、schema、Designer 消费链路、Runtime 识别链路和 `hy-asset-service` 读取方式；
4. 将设计验证稿、结构线稿和正式可消费资产混在一起。

本文件用于纠偏：先理解现有资产体系，再决定皮带机整机、组件、图片、状态、预览稿、文档分别进入哪个边界。

## 2. 已确认的 assets 顶层体系

`assets/CATALOG.md` 已经明确当前 `assets/` 是三层体系：

```text
assets/
├── foundation/   设计系统层 — Token、品牌、模拟数据
├── primitives/   通用图元层 — 跨行业可复用的矢量 SVG
├── domains/      行业层 — 特定行业的符号/场景/素材
└── models/       3D 模型
```

其中：

- `foundation/`：设计 Token、品牌、模拟数据；
- `primitives/`：跨行业可复用的矢量 SVG；
- `domains/`：行业特定素材，当前包括 mine/water/power/chemical 等行业边界；
- `models/`：3D 模型。

因此，后续不能再随意新建 `assets/huayan-industrial-assets-v0.4/` 这种平行目录。

## 3. primitives 层的职责

`primitives/` 是通用图元层，面向跨行业可复用 SVG 资产。

当前已包含：

```text
assets/primitives/icons/              UI 图标
assets/primitives/devices/            64×64 工业设备图元
assets/primitives/status/             状态指示器
assets/primitives/overlay/            交互覆盖层
assets/primitives/process/            工艺流程图元
assets/primitives/scenes/             场景布局图
assets/primitives/placeholders/       占位图
assets/primitives/backgrounds/        背景纹理
assets/primitives/industrial-assets/  工业资产目录 JSON
```

其中 `assets/primitives/devices/` 已经按技术域组织：

```text
computing/
drive/
electrical/
fluid/
material/
measure/
mining/
```

审查结论：

1. 通用 SVG 图标、通用 64×64 设备图元、通用状态和通用工艺符号应进入 `primitives/`；
2. 如果后续生成“通用驱动电机 SVG 图元”，应优先考虑 `assets/primitives/devices/drive/`；
3. 如果生成“通用皮带输送机简化 SVG 图元”，应优先考虑 `assets/primitives/devices/material/` 或 `assets/primitives/process/`，具体取决于它是设备符号还是流程段符号；
4. 高保真煤矿皮带机渲染图不应直接放入 `primitives/devices/`，因为它不是跨行业通用 64×64 矢量图元。

## 4. domains 层的职责

`domains/` 是行业层，用于特定行业的符号、场景和素材。

对当前任务而言，煤矿皮带机、转载点、水泵房等高保真资产如果强调“煤矿现场真实形状、装备布局、现场感”，应优先归入：

```text
assets/domains/mine/
```

但还需要进一步确认 `domains/mine/` 现有子目录职责，不能直接在其下新增混乱目录。

建议的边界：

| 素材类型 | 推荐层级 | 说明 |
|---|---|---|
| 真实煤矿皮带机高保真整机图 | domains/mine | 行业特定、非通用 SVG |
| 真实煤矿转载点 / 转运站图 | domains/mine | 行业特定、强现场结构 |
| 真实煤矿水泵房设备组图 | domains/mine 或 primitives + kit 组合 | 若强调煤矿现场，归 mine；若是通用泵组，可抽象进 primitives/industrial-assets |
| 煤流、煤仓、采煤机、支架等矿山对象 | domains/mine 或 primitives/devices/mining | 简化通用符号进 primitives；高保真场景/素材进 domains/mine |

## 5. industrial-assets 目录的职责

`assets/primitives/industrial-assets/README.md` 明确该目录存放可被 Designer / Runtime 消费的内置工业资产样例。

目录下的 `catalog.json` 当前包含三类索引：

```json
{
  "templates": ["templates/template.pump-station-overview.json"],
  "kits": ["kits/kit.pump-station-monitoring.json"],
  "components": [
    "components/component.industrial-pump.json",
    "components/component.industrial-metric-card.json"
  ]
}
```

审查结论：

1. `industrial-assets/` 不是图片仓库；
2. 它是 Designer / Runtime 可消费的资产定义目录；
3. 新增皮带机、电机、滚筒、托辊等如果要进入资产目录，必须以 component / kit / template JSON 形式进入，而不是只放 PNG/SVG；
4. component JSON 需要加入 `catalog.json` 的 `components` 数组；
5. conveyor 相关套件需要加入 `kits`；
6. conveyor 相关页面模板需要加入 `templates`。

## 6. schema 约束

### 6.1 component.schema.json

组件定义必须包含：

```text
id
type
name
version
category
runtimeEntryUri
```

可选字段包括：

```text
description
designerEntryUri
defaultSize
editableProperties
bindableProperties
actions
```

这说明当前资产组件的正式定义是“组件能力契约”，不是单纯的图片文件。

### 6.2 kit.schema.json

套件定义必须包含：

```text
id
name
version
components
```

可选字段包括：

```text
industry
scenario
description
tagTemplates
alarmRules
trendConfigs
```

这说明皮带机套件应包含电机、皮带、滚筒、托辊等组件 ID，并补充速度、电流、温度、跑偏、急停等 tagTemplates。

### 6.3 template.schema.json

模板定义必须包含：

```text
id
name
version
kind
requiredKits
pages
```

这说明“主运输工艺模板”不应只是图像，而应声明依赖套件和 starterItems。

## 7. Designer 消费链路

`docs/03-architecture/designer-asset-catalog-integration.md` 定义了 Designer 资产目录消费接口。

关键点：

1. `DesignerAssetCatalog.snapshot()` 返回：

```js
{
  templates: [],
  kits: [],
  components: []
}
```

2. 组件库拖拽时需要保留：

```text
id
assetId
type
displayName
category
defaultSize
fromAssetCatalog
runtimeEntryUri
designerEntryUri
```

3. 组件库拖拽到画布后的 item 必须保留 `assetId`、`type`、`properties`。

4. 文档明确：不复制一套新的组件目录硬编码。

这意味着皮带机相关资产不能绕开资产目录，直接在 Designer 里硬编码。

## 8. Runtime / 服务消费链路

`AssetCatalogProvider` 读取 `catalog.json`，再按 `components`、`templates`、`kits` 中的相对路径读取 JSON 文件。

当前 provider 对 component 主要读取：

```text
id
type
name
category
description
defaultSize
runtimeEntryUri
designerEntryUri
```

因此：

1. 新增 component JSON 必须加入 catalog；
2. JSON 路径必须相对 catalog 所在目录；
3. runtimeEntryUri / designerEntryUri 目前只是字符串；
4. 图片素材本身是否可被 QML 加载，仍依赖资源是否进入 `resources.qrc` 或 QML 能访问的资源路径。

## 9. resources.qrc 约束

`resources.qrc` 已经把大量 `assets/primitives/...` SVG 纳入 qrc，访问路径为：

```text
qrc:/assets/primitives/...
```

并且已经包含：

```text
assets/primitives/industrial-assets/README.md
assets/primitives/industrial-assets/catalog.json
assets/primitives/industrial-assets/components/component.industrial-metric-card.json
assets/primitives/industrial-assets/components/component.industrial-pump.json
assets/primitives/industrial-assets/kits/kit.pump-station-monitoring.json
assets/primitives/industrial-assets/templates/template.pump-station-overview.json
```

结论：

1. 新增可消费资产定义文件，需要进入 `resources.qrc`；
2. 如果新增实际图片/SVG并希望 QML 以 qrc 方式访问，也需要进入 `resources.qrc`；
3. 如果只是设计审查图片，不应进入资源 qrc；
4. 当前部分文档提到 `assets/resources/industrial-assets/`，但实际 qrc 使用的是 `assets/primitives/industrial-assets/`，后续需要统一口径。

## 10. 当前 PR #842 的问题

当前 PR #842 中的以下路径属于临时验证目录，不应作为正式资产入库路径继续扩展：

```text
assets/huayan-industrial-assets-v0.4/
```

问题：

1. 不符合 `assets/CATALOG.md` 的三层体系；
2. 不属于 `foundation/`、`primitives/`、`domains/`、`models/` 任一既有边界；
3. 混合了结构线稿、预览、metadata、自检表；
4. 没有通过 catalog/schema/resources.qrc 消费链路。

可保留的内容：

```text
docs/huayan/模型与资产/*.md
```

这些文档属于设计开发说明、结构拆解、验收标准，可继续保留并进一步修正。

## 11. 皮带机资产正确入库建议

### 11.1 整机高保真图

如果只是设计阶段审核图：

```text
docs/huayan/模型与资产/ 或 docs/06-design/visual-baseline/
```

如果是可被 Designer/Runtime 消费的行业资产素材：

```text
assets/domains/mine/...
```

但需要先明确 `domains/mine/` 现有子目录结构和命名约束。

### 11.2 通用图元

通用图元进入：

```text
assets/primitives/devices/drive/       # 电机、减速机等通用驱动设备 SVG
assets/primitives/devices/material/    # 输送机、煤仓、物料处理设备 SVG
assets/primitives/process/             # 流程段、流向、连接线等工艺符号
assets/primitives/status/              # 状态指示
assets/primitives/overlay/             # 选择框、状态覆盖层、摄像头链接等
```

### 11.3 可消费资产定义

资产目录定义进入：

```text
assets/primitives/industrial-assets/components/
assets/primitives/industrial-assets/kits/
assets/primitives/industrial-assets/templates/
assets/primitives/industrial-assets/catalog.json
```

建议新增：

```text
components/component.conveyor.motor.json
components/component.conveyor.reducer.json
components/component.conveyor.coupling.json
components/component.conveyor.drive-pulley.json
components/component.conveyor.tail-pulley.json
components/component.conveyor.trough-idler.json
components/component.conveyor.return-idler.json
components/component.conveyor.guard-rail.json
components/component.conveyor.pull-switch.json
kits/kit.conveyor-monitoring.json
templates/template.conveyor-overview.json
```

这些 JSON 必须符合 schema，并加入 `catalog.json`。

### 11.4 图片 / PNG / WebP

当前 schema 并没有直接定义 `imageUri`、`previewUri`、`assetImageUri` 之类字段。

因此高保真 PNG/WebP 如何进入可消费资产体系，需要先补契约，不能直接把图片塞进 component JSON。

可选路线：

1. 先扩展 component schema，增加 previewUri / visualAssetUri / thumbnailUri；
2. 或通过 designerEntryUri / runtimeEntryUri 指向 QML 包装组件，由 QML 内部使用图片；
3. 或暂时只把图片作为 `domains/mine` 行业素材，不纳入 asset catalog 消费闭环。

## 12. 下一步执行建议

1. 停止向 `assets/huayan-industrial-assets-v0.4/` 继续新增文件；
2. 清理或迁移当前 PR #842 中错误的临时 assets 目录；
3. 保留并修正文档到 `docs/huayan/模型与资产/`；
4. 先新增 conveyor 组件的 JSON 定义，遵守 `component.schema.json`；
5. 新增 `kit.conveyor-monitoring.json` 和可选 `template.conveyor-overview.json`；
6. 更新 `catalog.json`；
7. 更新 `resources.qrc`；
8. 图片类高保真资产在 schema 扩展前，不直接宣称已进入 Designer / Runtime 消费闭环。

## 13. 当前结论

本次审查后的正确理解是：

```text
assets 不是一个普通素材文件夹，而是分层资产体系。

primitives 负责通用可复用图元和内置工业资产定义；
domains 负责行业特定素材；
industrial-assets 负责 Designer / Runtime 可消费的 template / kit / component JSON；
resources.qrc 负责 Qt/QML 资源打包入口；
schemas/assets 负责资产契约；
DesignerAssetCatalog 和 AssetCatalogProvider 负责消费链路。
```

因此，皮带机相关工作应分成三件事：

```text
1. 高保真视觉素材：先作为设计基准或行业素材；
2. 通用 SVG 图元：进入 primitives 对应技术域；
3. 可消费资产组件：进入 industrial-assets 的 component / kit / template JSON，并接入 catalog 和 qrc。
```
