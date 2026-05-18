# ProjectDocument 顶层模型规范

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-18
> 关联：#265 产品定义、#266 发布门槛、#247 WBS、#260 技术架构

## 1. 顶层结构

```json
{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "project": { /* ProjectModel */ },
  "metadata": { /* DocumentMetadata */ }
}
```

| 字段 | 类型 | 说明 |
|------|------|------|
| documentVersion | string | 文档格式版本，独立于项目版本 |
| documentType | string | 固定为 `huayan-project` |
| storageFormat | string | 当前为 `json` |
| project | object | ProjectModel 主对象 |
| metadata | object | 文档元数据 |

## 2. 版本字段

| 字段 | 位置 | 说明 | 示例 |
|------|------|------|------|
| schemaVersion | project.schemaVersion | 工程 schema 版本 | `1.0.0` |
| documentVersion | 顶层 | 文档格式版本 | `1.0.0` |
| appVersion | project.appVersion | 创建工程的应用版本 | `0.1.0.0` |
| projectVersion | project.projectVersion | 工程自身版本 | `0.1.0.0` |

## 3. ProjectModel 字段

| 字段 | 类型 | 必需 | 说明 | Designer | Runtime |
|------|------|------|------|----------|---------|
| projectId | string | ✅ | 工程唯一标识 | 创建 | 只读 |
| name | string | ✅ | 工程名 | 读写 | 只读 |
| entryPageId | string | ✅ | 启动页 ID | 读写 | 读取 |
| designResolution | object | ✅ | `{width, height}` | 读写 | 读取 |
| schemaVersion | string | ✅ | schema 版本 | 创建 | 读取 |
| projectVersion | string | | 工程版本 | 读写 | 读取 |
| appVersion | string | | 应用版本 | 创建 | 读取 |
| tags | array | | Tag 定义列表 | 读写 | 读取 |
| pages | array | ✅ | 页面列表 | 读写 | 读取 |
| dataSources | array | | 数据源配置 | 读写 | 读取 |
| alarms | array | | 告警规则，V0.1 可为空 | 读写 | 读取 |
| trends | array | | 趋势配置，V0.1 可为空 | 读写 | 读取 |
| theme | object | | 主题配置 | 读写 | 读取 |

## 4. Project Metadata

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

## 5. 模型关系

```text
ProjectDocument
  ├── metadata         文档元数据
  └── project          ProjectModel
        ├── projectId / name / entryPageId
        ├── schemaVersion / projectVersion / appVersion
        ├── designResolution
        ├── theme
        ├── tags[]              Tag 定义
        │     └── tag           单个 tag（name / dataType / value / quality）
        ├── pages[]             页面列表
        │     └── page          单个页面
        │           ├── id / title / width / height / background
        │           └── items[] 组件实例
        │                 └── item
        │                       ├── id / type / x / y / width / height
        │                       ├── properties
        │                       ├── bindings        弱结构绑定
        │                       ├── bindingModels[] 结构化绑定
        │                       ├── actions         弱结构动作
        │                       └── actionModels[]  结构化动作
        ├── dataSources[]      数据源配置
        │     └── dataSource    单个数据源
        │           ├── type / id / label
        │           ├── config  协议配置
        │           └── tagMappings[]
        ├── alarms[]           告警规则，引用 tag / binding / action
        └── trends[]           趋势配置，引用 tag / dataSource
```

## 6. DataFlow / EventFlow / RuntimeGraph 表达边界

ProjectDocument 是工程模型事实源，但不要求在 V0.1.0.0 内形成独立的完整图数据库或复杂流程引擎。

| 模型 | ProjectDocument 中的表达 | Runtime 使用方式 | V0.1 边界 |
|------|--------------------------|------------------|-----------|
| DataFlow | 由 `tags[]`、`dataSources[]`、`tagMappings[]`、`bindingModels[]` 共同表达 | RuntimeDataBridge / BindingEngine 读取并驱动 UI 属性 | 支持 tag value / quality 到 Runtime 的最小链路 |
| EventFlow | 由 `actionModels[]` 与组件触发事件表达 | ActionDispatcher 消费动作并写 tag 或调用服务 | 支持最小 UI 事件到动作执行闭环 |
| RuntimeGraph | Runtime 加载 ProjectDocument 后生成的运行期连接关系 | Runtime 内部构建，不直接作为 V0.1 持久化主模型 | V0.1 只要求可由 ProjectDocument 推导，不要求单独存储 |
| AlarmFlow | 由 `alarms[]` 引用 tag / condition / action | Runtime 后续消费 | V0.1 可为空或作为后续扩展字段 |
| TrendFlow | 由 `trends[]` 引用 tag / sampling / retention | Runtime 后续消费 | V0.1 可为空或作为后续扩展字段 |

## 7. ID / 引用规则

- `projectId`：UUID v4 或 slug（`huayan-v1-baseline`）
- `page.id`：`page-<n>` 或 `page-<slug>`
- `item.id`：`<component-type>-<n>`
- `actionModel.id`：`<item-id>-action-<trigger>`
- `bindingModel.id`：`<item-id>-binding-<property>`
- `dataSource.id`：`<type>-<n>`
- `alarm.id`：`alarm-<tag-or-domain>-<n>`
- `trend.id`：`trend-<tag-or-domain>-<n>`
- `tag.name`：蛇形命名（`temperature`、`motor_status`）

引用规则：

- `bindingModel.sourceRef` 引用 `tag.name` 或数据源输出。
- `actionModel.targetRef` 引用 `tag.name`、服务 ID 或组件 ID。
- `dataSource.tagMappings[].tagName` 必须引用已定义 tag，或在加载时由 ProjectValidator 标记为待补齐。
- `alarms[].sourceRef` 与 `trends[].sourceRef` 优先引用 `tag.name`。

## 8. Designer / Runtime 边界

| 领域 | Designer | Runtime |
|------|----------|---------|
| project 元数据 | 创建、编辑 | 只读加载 |
| pages 结构 | 创建、编辑 | 只读加载 |
| items 布局 | 创建、编辑 | 只读加载 |
| properties | 编辑 | 读取 + 驱动 |
| bindings/bindingModels | 编辑 | 消费执行 |
| actions/actionModels | 编辑 | 消费执行 |
| tags | 编辑 | 读取 + 更新值 |
| dataSources | 编辑 | 读取 + 连接 |
| alarms | 编辑规则 | V0.1 可忽略或只读 |
| trends | 编辑配置 | V0.1 可忽略或只读 |
| theme | 编辑 | 读取 |

## 9. 最小工程示例

```json
{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "project": {
    "schemaVersion": "1.0.0",
    "projectVersion": "0.1.0.0",
    "projectId": "minimal-demo",
    "name": "Minimal Demo",
    "entryPageId": "page-main",
    "designResolution": { "width": 1920, "height": 1080 },
    "tags": [
      { "name": "temperature", "dataType": "double", "value": 23.5, "quality": 0 }
    ],
    "dataSources": [
      {
        "id": "static-1",
        "type": "static",
        "label": "Static Demo",
        "tagMappings": [
          { "tagName": "temperature", "sourcePath": "value" }
        ]
      }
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
            "x": 20, "y": 20, "width": 200, "height": 100,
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
    "alarms": [],
    "trends": [],
    "theme": {}
  },
  "metadata": {
    "name": "Minimal Demo",
    "industry": "mining",
    "targetRuntime": "0.1.0.0"
  }
}
```

## 10. 关联 Issue

- #247 WBS 总索引
- #260 技术架构规划
- #265 产品定义
- #266 发布门槛
- #145 BindingModel schema
- #148 ActionModel schema
- #151 DataSourceNode
- #153 TagQuality
- #164 工程文件格式规范
