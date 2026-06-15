# <设备名称> Device Pack

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: YYYY-MM-DD
> Pair: N/A
> Issue: #<issue>

本文定义 `<设备名称>` 设备包规格。设备包负责沉淀可复用组件、标签、绑定、动作、报警、趋势和诊断模板。

## 1. 设备定位

说明设备对象、适用场景和复用边界。

## 2. 技术映射

| 设备内容 | Huayan 技术对象 |
|---|---|
| 设备图元 | ComponentModel |
| 设备点位 | TagModel template |
| 组件属性绑定 | BindingModel template |
| 设备动作 | ActionModel template |
| 设备提示与异常 | AlarmModel template |
| 设备曲线 | TrendModel template |
| 设备诊断 | Diagnostics template |

## 3. TagModel 模板

| 标签 | 类型 | 说明 |
|---|---|---|
| `<device>.running` | bool | 运行状态。 |
| `<device>.fault` | bool | 故障状态。 |
| `<device>.quality` | enum | 数据质量。 |

## 4. ComponentModel 模板

| 属性 | 绑定标签 | 说明 |
|---|---|---|
| `state` | `<device>.running`、`<device>.fault` | 设备显示状态。 |
| `quality` | `<device>.quality` | 数据质量显示。 |

## 5. ActionModel 模板

| 动作 | 说明 |
|---|---|
| 打开详情 | 打开设备详情页面或弹窗。 |
| 打开趋势 | 打开设备趋势页面。 |
| 跳转场景 | 跳转设备所属场景。 |

## 6. AlarmModel 模板

| 模板 | 条件 | 说明 |
|---|---|---|
| `<device>.fault` | `<device>.fault == true` | 设备状态提示。 |
| `<device>.quality` | `<device>.quality != good` | 数据质量提示。 |

## 7. TrendModel 模板

| 曲线组 | 标签 | 说明 |
|---|---|---|
| `<device>-trend` | `<device>.*` | 设备关键变量曲线。 |
