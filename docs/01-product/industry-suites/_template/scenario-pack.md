# <场景名称> Scenario Pack

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: YYYY-MM-DD
> Pair: N/A
> Issue: #<issue>

本文定义 `<场景名称>` 场景包规格。场景包负责组合页面、组件、标签、绑定、动作、报警和趋势，不重复定义可沉淀到 Device Pack 或 Integration Pack 的内容。

## 1. 场景定位

说明该场景覆盖的现场对象、页面范围和工程交付边界。

## 2. 技术映射

| 场景内容 | Huayan 技术对象 |
|---|---|
| 场景页面 | PageModel |
| 页面组件 | ComponentModel references |
| 场景标签组 | TagModel group |
| 属性映射 | BindingModel list |
| 页面导航、详情、确认、联动 | ActionModel list |
| 场景提示与异常 | AlarmModel list |
| 场景曲线 | TrendModel list |

## 3. 页面模板

| 页面 | 说明 |
|---|---|
| `<overview-page>` | 场景总览页面。 |
| `<detail-page>` | 设备或区域详情页面。 |
| `<alarm-trend-page>` | 报警与趋势页面。 |

## 4. 标签组

| 标签组 | 来源 | 说明 |
|---|---|---|
| `<tag-group>` | Device Pack / Integration Pack | 场景引用的标签集合。 |

## 5. Device Pack 引用

- `<device-pack>.md`

## 6. Integration Pack 引用

- `<integration-pack>.md`

## 7. 动作模板

| 触发 | 动作 | ActionModel |
|---|---|---|
| `<trigger>` | `<action>` | `<action-model>` |

## 8. 报警与趋势模板

| 类型 | 模板 | 技术对象 |
|---|---|---|
| 报警 | `<alarm-template>` | AlarmModel |
| 趋势 | `<trend-template>` | TrendModel |

## 9. 交付物

- PageModel 模板。
- TagModel 分组引用。
- BindingModel 模板。
- ActionModel 模板。
- AlarmModel 模板。
- TrendModel 模板。
