# Huayan 模型与资产文档

> Status: review-draft  
> Scope: Huayan 工程模型、工程资产、资产包、发布包和模型兼容体系

## 1. 文档定位

模型与资产体系定义 Huayan 如何表达、组织、复用、校验、发布和兼容工程内容。

它回答：

1. Huayan 如何表达一个工业应用；
2. 用户如何从空白工程开始建模；
3. 工程内容如何沉淀为可复用资产；
4. 资产包如何导入、导出、引用和版本化；
5. 工程模型如何校验、发布和兼容升级。

## 2. 核心边界

| 内容 | 归属 |
|---|---|
| 当前工程事实源 | `ProjectDocument` / `hy-service-engineering-project` |
| 可复用资产 | `EngineeringAsset` / `hy-service-engineering-asset` |
| 资产包 | `AssetPackage` / `hy-service-engineering-asset` |
| 发布包 | `RuntimePackage` / `hy-service-engineering-package` |
| 部署配置 | `DeploymentProfile` / `hy-service-engineering-deployment` |
| 运行实时状态 | `hy-service-runtime-state` |
| 历史归档 | `hy-service-storage-history` |
| 资源文件 | `hy-service-storage-resource` |

## 3. 模型主线

```text
空白工程
→ ProjectDocument
→ ProjectModel
→ EngineeringAsset / AssetPackage
→ ModelValidationResult
→ ProjectSnapshot
→ RuntimePackage
→ RuntimeInstance
```

## 4. 核心模型对象

| 模型对象 | 中文名 | 主责服务 |
|---|---|---|
| `ProjectDocument` | 工程事实源 | `hy-service-engineering-project` |
| `ProjectModel` | 工程模型集合 | `hy-service-engineering-project` |
| `ObjectModel` | 对象模型 | `hy-service-engineering-project` |
| `TagModel` | 点位模型 | `hy-service-engineering-project` |
| `PageModel` | 页面模型 | `hy-service-engineering-project` |
| `BindingModel` | 绑定模型 | `hy-service-engineering-project` |
| `ActionModel` | 动作模型 | `hy-service-engineering-project` / `hy-service-runtime-action` 解释执行 |
| `RuleModel` | 规则模型 | `hy-service-engineering-project` / `hy-service-runtime-rule` 解释执行 |
| `AlarmModel` | 告警模型 | `hy-service-engineering-project` / `hy-service-runtime-alarm` 解释执行 |
| `TrendModel` | 趋势模型 | `hy-service-engineering-project` / `hy-service-runtime-trend` 解释执行 |
| `AdapterMappingModel` | 接入映射模型 | `hy-service-engineering-project` / `hy-service-adapter-*` 解释执行 |
| `EngineeringAsset` | 工程资产 | `hy-service-engineering-asset` |
| `AssetPackage` | 资产包 | `hy-service-engineering-asset` |
| `ProjectSnapshot` | 工程发布快照 | `hy-service-engineering-project` 生成，`hy-service-engineering-package` 使用 |
| `RuntimePackage` | 运行发布包 | `hy-service-engineering-package` |
| `DeploymentProfile` | 部署配置 | `hy-service-engineering-deployment` |

## 5. Schema 文件

| Schema | 路径 | 说明 |
|---|---|---|
| ProjectDocument | `schema/project-document.schema.json` | 工程事实源字段级结构 |
| ProjectModel | `schema/project-model.schema.json` | 工程模型集合字段级结构 |

## 6. 后续细化文档

后续应继续补齐：

```text
01-模型体系设计说明书.md
02-工程模型规范.md
03-对象与点位模型规范.md
04-页面与绑定模型规范.md
05-动作规则告警趋势模型规范.md
06-接入映射模型规范.md
07-工程资产与资产包规范.md
08-从零建模规范.md
09-模型校验规则.md
10-模型版本与兼容规范.md
```

本 README 和 Schema 文件作为 Coding Agent 可执行规格包的第一批模型输入。
