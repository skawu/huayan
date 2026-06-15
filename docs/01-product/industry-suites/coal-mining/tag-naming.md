# 煤矿行业套件 Tag 命名规范

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #699

本文定义煤矿行业套件的 Tag 命名规范。Tag 命名用于统一 Scenario Pack、Device Pack、Integration Pack 和 Demo Package 的变量组织方式。

## 1. 命名结构

煤矿套件 Tag 使用以下结构：

```text
coal.<area>.<system>.<device>.<property>
```

| 段 | 含义 | 示例 |
|---|---|---|
| `coal` | 行业前缀 | `coal` |
| `<area>` | 区域或场景 | `longwall`、`belt`、`pumpRoom`、`substation`、`video`、`voice` |
| `<system>` | 系统或子系统 | `production`、`transport`、`drainage`、`power`、`comm` |
| `<device>` | 设备对象 | `shearer`、`scraper`、`pump01`、`camera01`、`phone01` |
| `<property>` | 属性 | `running`、`fault`、`current`、`quality` |

## 2. 标准属性

| 属性 | 类型 | 说明 |
|---|---|---|
| `running` | bool | 运行状态。 |
| `fault` | bool | 故障状态。 |
| `online` | bool | 在线状态。 |
| `current` | number | 电流。 |
| `temperature` | number | 温度。 |
| `pressure` | number | 压力。 |
| `flow` | number | 流量。 |
| `position` | number | 位置。 |
| `state` | enum | 综合状态。 |
| `quality` | enum | 数据质量。 |

## 3. 场景示例

| 场景 | Tag 示例 |
|---|---|
| 综采工作面 | `coal.longwall.production.shearer.position` |
| 综采工作面 | `coal.longwall.production.scraper.current` |
| 皮带运输 | `coal.belt.transport.main001.running` |
| 泵房 | `coal.pumpRoom.drainage.pump01.pressure` |
| 变电所 | `coal.substation.power.feeder01.current` |
| 视频 | `coal.video.comm.camera01.online` |
| 语音 | `coal.voice.comm.phone01.online` |
| 环境 | `coal.longwall.env.ch4.value` |

## 4. 质量命名

每个外部数据源接入的关键设备应具备质量标签：

```text
coal.<area>.<system>.<device>.quality
```

质量值使用：

| 值 | 含义 |
|---|---|
| `good` | 数据正常。 |
| `timeout` | 数据超时。 |
| `invalid` | 数据无效。 |
| `offline` | 数据源离线。 |
| `mock` | 样板数据。 |

## 5. 复用规则

- Scenario Pack 只能引用 Tag，不重复定义设备通用属性。
- Device Pack 定义设备通用 Tag 模板。
- Integration Pack 定义外部数据到 Tag 的映射。
- Demo Package 使用 Mock 数据填充 Tag。
