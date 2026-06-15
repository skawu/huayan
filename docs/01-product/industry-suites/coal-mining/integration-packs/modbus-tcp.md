# Modbus TCP Integration Pack

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #679

Modbus TCP 接入包定义煤矿套件通过网关或设备采集工业变量的 DataSourceModel 规格。

## 1. 技术映射

| 内容 | 技术对象 |
|---|---|
| 连接参数 | DataSourceModel |
| 寄存器映射 | Tag source mapping |
| 采样周期 | DataSourceModel sampling |
| 数据质量 | Tag quality |
| 通信诊断 | Diagnostics |

## 2. 标签映射

| 字段 | 说明 |
|---|---|
| sourceId | 数据源标识。 |
| address | 设备地址。 |
| function | 读取方式。 |
| register | 寄存器地址。 |
| dataType | 数据类型。 |
| scale | 缩放系数。 |
| qualityPolicy | 质量映射策略。 |

## 3. 交付物

- DataSourceModel 模板。
- Tag 映射模板。
- 采样策略模板。
- 诊断策略模板。
