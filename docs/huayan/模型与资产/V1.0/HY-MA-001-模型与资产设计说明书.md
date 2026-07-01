# 模型与资产设计说明书

> 文档编码：HY-MA-001  
> 文档名称：模型与资产设计说明书  
> 版本号：V1.0  
> 修订内容：初次编写  
> 状态：正式发布  
> 适用范围：Huayan 工程模型、工程资产、资产包、发布包模型  
> 更新日期：2026-07-01

## 1. 文档目的

本文档定义 Huayan V1.0 的工程模型、工程资产、资产包、发布快照和运行发布包的数据结构与边界。

## 2. 模型主线

```text
ProjectDocument
→ ProjectModel
→ EngineeringAsset / AssetPackage
→ ModelValidationResult
→ ProjectSnapshot
→ RuntimePackage
→ RuntimeInstance
```

## 3. 核心数据归属

| 数据对象 | 主责服务 |
|---|---|
| `ProjectDocument` | `hy-service-engineering-project` |
| `ProjectModel` | `hy-service-engineering-project` |
| `EngineeringAsset` | `hy-service-engineering-asset` |
| `AssetPackage` | `hy-service-engineering-asset` |
| `ProjectSnapshot` | `hy-service-engineering-project` 生成，`hy-service-engineering-package` 使用 |
| `RuntimePackage` | `hy-service-engineering-package` |
| `DeploymentProfile` | `hy-service-engineering-deployment` |
| `RuntimeState` | `hy-service-runtime-state` |

## 4. ProjectDocument V1.0

| 字段 | 类型 | 说明 |
|---|---|---|
| `schemaVersion` | string | 固定为 `1.0.0`。 |
| `projectId` | string | 工程唯一标识。 |
| `metadata` | object | 工程名称、描述、状态、创建时间、更新时间和当前修订。 |
| `model` | ProjectModel | 当前工程模型集合。 |
| `assetReferences` | array | 当前工程引用的资产和资产包版本。 |
| `deploymentProfileRef` | string | 部署配置引用。 |
| `revisions` | array | 工程修订记录。 |
| `validation` | object | 最近一次校验摘要。 |

## 5. ProjectModel V1.0

| 字段 | 类型 | 说明 |
|---|---|---|
| `objects` | ObjectModel[] | 工程对象。 |
| `tags` | TagModel[] | 工程点位。 |
| `pages` | PageModel[] | 工程页面。 |
| `bindings` | BindingModel[] | 页面和状态绑定。 |
| `actions` | ActionModel[] | 可执行动作定义。 |
| `rules` | RuleModel[] | 运行规则定义。 |
| `events` | EventModel[] | 工程事件定义。 |
| `trends` | TrendModel[] | 趋势定义。 |
| `adapterMappings` | AdapterMappingModel[] | 外部接入映射。 |

## 6. 子模型字段

| 模型 | 必填字段 | 说明 |
|---|---|---|
| `ObjectModel` | `objectId`、`objectName`、`objectType` | 描述工程对象。 |
| `TagModel` | `tagId`、`tagName`、`dataType` | 描述运行状态点。 |
| `PageModel` | `pageId`、`pageName`、`componentTree` | 描述页面结构。 |
| `BindingModel` | `bindingId`、`sourceRef`、`targetRef` | 描述绑定关系。 |
| `ActionModel` | `actionId`、`actionName`、`route` | 描述动作定义。 |
| `RuleModel` | `ruleId`、`ruleName`、`expression` | 描述规则定义。 |
| `EventModel` | `eventId`、`eventName`、`condition` | 描述事件定义。 |
| `TrendModel` | `trendId`、`tagRefs`、`sampleIntervalMs` | 描述趋势采样。 |
| `AdapterMappingModel` | `mappingId`、`adapterType`、`targetTag`、`externalAddress` | 描述接入映射。 |

## 7. 工程资产 V1.0

| 对象 | 字段 | 说明 |
|---|---|---|
| `EngineeringAsset` | `assetId`、`assetType`、`assetName`、`assetVersion`、`content`、`resourceRefs`、`compatibility` | 可复用资产。 |
| `AssetPackage` | `packageId`、`packageName`、`packageVersion`、`manifest`、`assets`、`resourceRefs` | 资产包。 |
| `AssetManifest` | `schemaVersion`、`packageVersion`、`dependencies`、`resources`、`compatibility` | 资产包清单。 |

## 8. 发布模型 V1.0

| 对象 | 字段 | 说明 |
|---|---|---|
| `ProjectSnapshot` | `snapshotId`、`projectId`、`revision`、`model`、`assetReferences`、`createdAt` | 冻结工程视图。 |
| `RuntimePackage` | `packageId`、`packageVersion`、`manifest`、`modelSnapshot`、`resourceBundleRef` | 可运行发布包。 |
| `RuntimePackageManifest` | `schemaVersion`、`projectId`、`projectRevision`、`assetVersions`、`resourceRefs`、`createdAt` | 发布包清单。 |

## 9. 校验规则 V1.0

| 校验类型 | 规则 |
|---|---|
| 结构校验 | 必填字段完整，ID 唯一，数组结构合法。 |
| 引用校验 | `sourceRef`、`targetRef`、`tagRefs`、`assetReferences` 必须可解析。 |
| 类型校验 | 绑定源、目标、表达式和动作参数类型必须匹配。 |
| 发布校验 | 发布前不得存在 blocker 和 error。 |
| 版本校验 | 模型、资产、发布包和运行服务版本必须兼容。 |

## 10. V1.0 不支持范围

1. 在线多人实时协同模型合并不进入 V1.0；
2. 未经登记的动态脚本模型不进入 V1.0；
3. 物理删除工程不进入 V1.0；
4. 资产包跨主版本自动无提示升级不进入 V1.0。

## 11. 修订记录

| 版本号 | 修订内容 | 日期 |
|---|---|---|
| V1.0 | 初次编写 | 2026-07-01 |
