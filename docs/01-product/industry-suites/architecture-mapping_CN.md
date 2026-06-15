# 行业套件与技术架构映射

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #679

本文定义行业套件资产与 Huayan 技术架构对象之间的映射关系。

## 1. 总体映射

| 套件资产 | 技术对象 | 说明 |
|---|---|---|
| Industry Suite | ProjectDocument | 行业套件定义工程根模型、页面集合、标签集合、数据源集合和交付规则。 |
| Scenario Pack | PageModel | 场景包定义页面、区域、组件树、绑定、动作、报警和趋势组合。 |
| Device Pack | ComponentModel / TagModel | 设备包定义设备组件、状态样式、点位模板和诊断规则。 |
| Integration Pack | DataSourceModel | 接入包定义数据源、连接参数、采样策略、质量映射和异常处理。 |
| Binding Template | BindingModel | 绑定模板定义标签、表达式和组件属性之间的映射。 |
| Action Template | ActionModel | 动作模板定义导航、确认、写值、弹窗和联动规则。 |
| Alarm Template | AlarmModel | 报警模板定义条件、等级、确认、恢复和展示规则。 |
| Trend Template | TrendModel | 趋势模板定义采样对象、曲线组合和显示策略。 |
| Demo Package | ProjectDocument + sample-data | 演示包提供可加载工程模型和样板数据。 |

## 2. Scenario Pack 结构

每个场景包映射为一个或多个 PageModel，并包含场景级标签、绑定、动作、报警和趋势模板。

```text
Scenario Pack
  -> PageModel
  -> ComponentModel references
  -> TagModel group
  -> BindingModel list
  -> ActionModel list
  -> AlarmModel list
  -> TrendModel list
```

## 3. Device Pack 结构

每个设备包定义设备组件、点位、状态和动作模板。

```text
Device Pack
  -> ComponentModel
  -> TagModel template
  -> BindingModel template
  -> AlarmModel template
  -> ActionModel template
  -> Diagnostics template
```

## 4. Integration Pack 结构

每个接入包定义数据源模型和标签质量映射。

```text
Integration Pack
  -> DataSourceModel
  -> Tag source mapping
  -> Quality mapping
  -> Timeout policy
  -> Diagnostics policy
```

## 5. 复用规则

通用模型能力沉淀到 Core Kit。行业语义保留在 Industry Suite。场景组合保留在 Scenario Pack。设备通用属性沉淀到 Device Pack。协议与数据源接入沉淀到 Integration Pack。
