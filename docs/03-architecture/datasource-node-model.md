# DataSourceNode 格式约束（迁移输入）

> Status: migration-input
> Maintainer: Software Design Owner
> Last updated: 2026-07-29
> 关联：#151、#273、#152

## 模型定位

DataSourceNode 描述外部数据来源的配置格式和点位映射关系，不包含实时协议执行逻辑。协议连接、轮询、重连和数据转换由对应 Adapter 实现。

本页只保留字段、类型和约束，不提供任何数据源、设备、网络地址、点位或 ProjectDocument 实例。阶段 C 将其迁移到软件设计体系并与目标 Schema 核验。

## 顶层字段

| 字段 | 类型 | 必需 | 约束 |
|---|---|---:|---|
| `id` | string | 是 | 在所属工程范围内唯一 |
| `type` | string | 是 | 必须引用已登记的数据源类型 |
| `name` | string | 否 | 仅用于显示和诊断 |
| `enabled` | boolean | 否 | 缺省行为由目标 Schema 定义 |
| `config` | object | 否 | 结构由对应 Adapter 契约约束 |
| `tagMappings` | array | 否 | 每项必须符合点位映射格式 |

## 点位映射字段

| 字段 | 类型 | 必需 | 约束 |
|---|---|---:|---|
| `tagName` | string | 是 | 引用已定义的 Tag |
| `address` | integer/string | 依协议 | 地址语法由协议 Adapter 约束 |
| `quantity` | integer | 否 | 必须为正数 |
| `slaveId` | integer | 依协议 | 取值范围由协议约束 |
| `registerType` | string | 依协议 | 必须属于 Adapter 支持集合 |
| `dataType` | string | 是 | 必须属于平台数据类型目录 |
| `scale` | number | 否 | 数据变换参数 |
| `offset` | number | 否 | 数据变换参数 |

## 类型职责

| 类型类别 | 配置职责 | 执行职责 |
|---|---|---|
| 静态数据源 | 声明受控常量或测试输入格式 | 由测试/模拟 Adapter 提供 |
| 模拟数据源 | 声明变化模式与质量状态格式 | 由模拟服务执行 |
| Modbus TCP | 声明连接参数与寄存器映射格式 | 由 Modbus Adapter 执行 |

## 关系与限制

- `tagMappings.tagName` 只能引用工程中已定义的 Tag。
- `config` 只能由匹配 `type` 的 Adapter 解释。
- DataSourceNode 不直接写入 UI，不拥有运行数据，也不替代 Binding。
- 本页不是 ProjectDocument 根格式事实源；最终字段以目标 Schema 和专项软件设计为准。
