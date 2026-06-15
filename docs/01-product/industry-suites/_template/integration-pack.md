# <接入名称> Integration Pack

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: YYYY-MM-DD
> Pair: N/A
> Issue: #<issue>

本文定义 `<接入名称>` 接入包规格。接入包负责描述 DataSourceModel、标签来源映射、质量映射、超时策略和诊断策略。

## 1. 接入定位

说明接入对象、数据范围、连接方式和边界。

## 2. 技术映射

| 接入内容 | Huayan 技术对象 |
|---|---|
| 数据源定义 | DataSourceModel |
| 标签来源 | Tag source mapping |
| 数据质量 | Quality mapping |
| 超时策略 | DataSourceModel timeout |
| 诊断输出 | Diagnostics policy |

## 3. DataSourceModel 模板

| 字段 | 说明 |
|---|---|
| `sourceId` | 数据源标识。 |
| `type` | 数据源类型。 |
| `endpoint` | 连接端点。 |
| `sampling` | 采样或更新策略。 |
| `qualityPolicy` | 质量映射策略。 |
| `diagnostics` | 诊断输出策略。 |

## 4. Tag 映射模板

| Tag | Source | 说明 |
|---|---|---|
| `<tag-path>` | `<source-path>` | 标签与外部数据字段映射。 |

## 5. 质量映射

| 来源状态 | Tag quality |
|---|---|
| 正常 | good |
| 超时 | timeout |
| 无效 | invalid |
| 离线 | offline |

## 6. 交付物

- DataSourceModel 模板。
- Tag source mapping 模板。
- Quality mapping 模板。
- Diagnostics 模板。
