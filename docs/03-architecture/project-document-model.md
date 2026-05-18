# ProjectDocument 顶层模型规范

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-18
> 关联：#265 产品定义、#266 发布门槛、#247 WBS、#260 技术架构

## 1. 当前实现与目标模型边界

Huayan 的工程事实源是 ProjectDocument / ProjectModel。当前 V0.1.0.0 的可持久化实现以 `ProjectModel` 为主；`docs` 中描述的 ProjectDocument 是上层目标模型，用于指导后续 schema 演进。

当前代码与 `schemas/project.schema.json` 支持的持久化字段必须优先于规划字段。本文将字段分为：

- **当前有效字段**：已经由 `ProjectModel::fromJson/toJson` 和 `schemas/project.schema.json` 支持。
- **规划扩展字段**：产品与架构上需要，但当前 V0.1.0.0 不能直接写入现有 project schema，否则可能被 schema 校验拒绝或被 round-trip save 丢弃。

## 2. 当前 V0.1 顶层结构

当前 schema 以 ProjectModel 作为工程 JSON 根对象：

```json
{
  "schemaVersion": "1.0.0",
  "projectId": "minimal-demo",
  "name": "Minimal Demo",
  "entryPageId": "page-main",
  "designResolution": { "width": 1920, "height": 1080 },
  "tags": [],
  "pages": [],
  "theme": {}
}
```

## 3. 目标 ProjectDocument 包装结构

后续可在 schema 迁移中引入外层 ProjectDocument 包装结构：

```json
{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "project": { /* ProjectModel */ },
  "metadata": { /* DocumentMetadata */ }
}
```

该包装结构是目标模型，不应在 V0.1.0.0 现有 project schema 中直接落地。

## 4. 版本字段

| 字段 | 位置 | 当前状态 | 说明 | 示例 |
|------|------|----------|------|------|
| schemaVersion | project.schemaVersion / 当前根对象 | 当前有效 | 工程 schema 版本 | `1.0.0` |
| documentVersion | 顶层 ProjectDocument | 规划扩展 | 文档格式版本 | `1.0.0` |
| projectVersion | project.projectVersion | 规划扩展 | 工程自身版本 | `0.1.0.0` |
| appVersion | project.appVersion 或 metadata | 规划扩展 | 创建工程的应用版本 | `0.1.0.0` |

## 5. 当前有效 ProjectModel 字段

| 字段 | 类型 | 必需 | 说明 | Designer | Runtime |
|------|------|------|------|----------|---------|
| schemaVersion | string | ✅ | schema 版本 | 创建 | 读取 |
| projectId | string | ✅ | 工程唯一标识 | 创建 | 只读 |
| name | string | ✅ | 工程名 | 读写 | 只读 |
| entryPageId | string | ✅ | 启动页 ID | 读写 | 读取 |
| designResolution | object | ✅ | `{width, height}` | 读写 | 读取 |
| tags | array | | Tag 定义列表 | 读写 | 读取 |
| pages | array | ✅ | 页面列表 | 读写 | 读取 |
| theme | object | ✅ | 主题配置 | 读写 | 读取 |

## 6. 规划扩展字段

以下字段属于目标 ProjectDocument / 后续 schema 迁移方向，不属于当前 V0.1 schema 的有效字段：

| 字段 | 建议位置 | 用途 | V0.1 处理方式 |
|------|----------|------|----------------|
| metadata | ProjectDocument 顶层 | 工程元数据 | 文档化规划，不直接写入当前根 schema |
| projectVersion | project | 工程自身版本 | 后续 schema 迁移引入 |
| appVersion | project 或 metadata | 创建/保存工程的应用版本 | 后续 schema 迁移引入 |
| dataSources | project | 数据源配置 | V0.1 可由运行配置/服务层承接，后续纳入 schema |
| alarms | project | 告警规则 | V0.1 可为空或外置，后续纳入 schema |
| trends | project | 趋势配置 | V0.1 可为空或外置，后续纳入 schema |

规划中的 metadata 示例：

```json
{
  "name": "Huayan V1 Baseline",
  "description": "Huayan 主样例工程",
  "industry": "mining",
  "targetRuntime": "0.1.0.0",
  "author": "",
  "createdAt": "2026-05-16T00:00:00Z",
  "updatedAt": "2026-05-16T00:00:00Z",
  "tags": []
}
```

## 7. 模型关系

```text
ProjectDocument（目标包装结构）
  ├── metadata                 规划扩展：文档元数据
  └── project / ProjectModel   当前工程主模型
        ├── schemaVersion / projectId / name / entryPageId
        ├── designResolution
        ├── theme
        ├── tags[]              当前有效：Tag 定义
        │     └── tag           name / dataType / value / quality
        ├── pages[]             当前有效：页面列表
        │     └── page
        │           ├── id / title / width / height / background
        │           └── items[]
        │                 └── item
        │                       ├── id / type / x / y / width / height
        │                       ├── properties
        │                       ├── bindings        弱结构绑定
        │                       ├── bindingModels[] 结构化绑定
        │                       ├── actions         弱结构动作
        │                       └── actionModels[]  结构化动作
        ├── dataSources[]       规划扩展：数据源配置
        ├── alarms[]            规划扩展：告警规则
        └── trends[]            规划扩展：趋势配置
```

## 8. DataFlow / EventFlow / RuntimeGraph 表达边界

ProjectDocument 是工程模型事实源，但 V0.1.0.0 不要求形成独立的完整图数据库或复杂流程引擎。

| 模型 | ProjectDocument 中的表达 | Runtime 使用方式 | V0.1 边界 |
|------|--------------------------|------------------|-----------|
| DataFlow | 当前由 `tags[]`、页面 `bindingModels[]` 表达；`dataSources[]` 为规划扩展 | RuntimeDataBridge / BindingEngine 读取并驱动 UI 属性 | 支持 tag value / quality 到 Runtime 的最小链路 |
| EventFlow | 由 `actionModels[]` 与组件触发事件表达 | ActionDispatcher 消费动作并写 tag 或调用服务 | 支持最小 UI 事件到动作执行闭环 |
| RuntimeGraph | Runtime 加载 ProjectModel 后生成的运行期连接关系 | Runtime 内部构建，不直接作为 V0.1 持久化主模型 | V0.1 只要求可由工程模型推导，不要求单独存储 |
| AlarmFlow | `alarms[]` 规划扩展 | Runtime 后续消费 | V0.1 可为空或外置 |
| TrendFlow | `trends[]` 规划扩展 | Runtime 后续消费 | V0.1 可为空或外置 |

## 9. ID / 引用规则

- `projectId`：UUID v4 或 slug（`huayan-v1-baseline`）。
- `page.id`：`page-<n>` 或 `page-<slug>`。
- `item.id`：`<component-type>-<n>`。
- `actionModel.id`：`<item-id>-action-<trigger>`。
- `bindingModel.id`：`<item-id>-binding-<property>`。
- `tag.name`：蛇形命名（`temperature`、`motor_status`）。
- 规划扩展中的 `dataSource.id`：`<type>-<n>`。
- 规划扩展中的 `alarm.id`：`alarm-<tag-or-domain>-<n>`。
- 规划扩展中的 `trend.id`：`trend-<tag-or-domain>-<n>`。

引用规则：

- `bindingModel.sourceRef` 引用 `tag.name` 或数据源输出。
- `actionModel.targetRef` 引用 `tag.name`、服务 ID 或组件 ID。
- 规划扩展中的 `dataSource.tagMappings[].tagName` 必须引用已定义 tag，或在加载时由 ProjectValidator 标记为待补齐。
- 规划扩展中的 `alarms[].sourceRef` 与 `trends[].sourceRef` 优先引用 `tag.name`。

## 10. Designer / Runtime 边界

| 领域 | Designer | Runtime |
|------|----------|---------|
| project 基本字段 | 创建、编辑 | 只读加载 |
| pages 结构 | 创建、编辑 | 只读加载 |
| items 布局 | 创建、编辑 | 只读加载 |
| properties | 编辑 | 读取 + 驱动 |
| bindings/bindingModels | 编辑 | 消费执行 |
| actions/actionModels | 编辑 | 消费执行 |
| tags | 编辑 | 读取 + 更新值 |
| theme | 编辑 | 读取 |
| dataSources | 后续 schema 迁移后编辑 | V0.1 可由服务/运行配置承接 |
| alarms | 后续 schema 迁移后编辑 | V0.1 可忽略或只读 |
| trends | 后续 schema 迁移后编辑 | V0.1 可忽略或只读 |

## 11. 当前 schema 可接受的最小工程示例

```json
{
  "schemaVersion": "1.0.0",
  "projectId": "minimal-demo",
  "name": "Minimal Demo",
  "entryPageId": "page-main",
  "designResolution": { "width": 1920, "height": 1080 },
  "tags": [
    { "name": "temperature", "dataType": "double", "value": 23.5, "quality": 0 }
  ],
  "pages": [
    {
      "id": "page-main",
      "title": "Main",
      "width": 1920,
      "height": 1080,
      "items": [
        {
          "id": "card-temp",
          "type": "HyMetricCard",
          "x": 20,
          "y": 20,
          "width": 200,
          "height": 100,
          "properties": { "title": "温度" },
          "bindingModels": [
            {
              "id": "card-temp-binding-value",
              "sourceType": "tag",
              "sourceRef": "temperature",
              "sourcePath": "value",
              "targetProperty": "value"
            }
          ],
          "actionModels": []
        }
      ]
    }
  ],
  "theme": {}
}
```

## 12. 关联 Issue

- #247 WBS 总索引
- #260 技术架构规划
- #265 产品定义
- #266 发布门槛
- #145 BindingModel schema
- #148 ActionModel schema
- #151 DataSourceNode
- #153 TagQuality
- #164 工程文件格式规范
