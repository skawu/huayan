# MQTT Integration Pack

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #679

MQTT 接入包定义煤矿套件通过消息主题接入边缘设备状态和外部系统数据的规格。

## 1. 技术映射

| 内容 | 技术对象 |
|---|---|
| Broker 连接 | DataSourceModel |
| Topic 映射 | Tag source mapping |
| 消息解析 | DataSource parser |
| 数据质量 | Tag quality |
| 诊断输出 | Diagnostics |

## 2. Topic 模板

| Topic | 用途 |
|---|---|
| `coal/longwall/+/state` | 工作面设备状态。 |
| `coal/belt/+/state` | 运输设备状态。 |
| `coal/video/+/state` | 视频节点状态。 |
| `coal/voice/+/state` | 通讯节点状态。 |
| `coal/notice/+/message` | 外部消息输入。 |

## 3. 交付物

- DataSourceModel 模板。
- Topic 到 Tag 映射模板。
- 消息解析模板。
- 数据质量模板。
