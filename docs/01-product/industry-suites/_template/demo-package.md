# <演示名称> Demo Package

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: YYYY-MM-DD
> Pair: N/A
> Issue: #<issue>

本文定义 `<演示名称>` 演示包规格。演示包用于展示 Industry Suite、Scenario Pack、Device Pack 与 Integration Pack 的组合方式。

## 1. 工程结构

| 内容 | Huayan 技术对象 |
|---|---|
| 样板工程 | ProjectDocument |
| 样板页面 | PageModel |
| 样板组件 | ComponentModel |
| 样板点表 | TagModel |
| 样板数据源 | DataSourceModel |
| 属性绑定 | BindingModel |
| 页面动作 | ActionModel |
| 状态提示 | AlarmModel |
| 样板曲线 | TrendModel |

## 2. 页面清单

| 页面 | 来源 |
|---|---|
| `<overview-page>` | Scenario Pack |
| `<detail-page>` | Scenario Pack / Device Pack |
| `<diagnostics-page>` | Core Kit |

## 3. 样板数据

| 数据组 | 来源 |
|---|---|
| `<tag-group>` | Mock Integration Pack |

## 4. 验证目标

- ProjectDocument 可加载。
- 页面模板可导航。
- 标签可绑定到组件属性。
- 动作可执行。
- 报警可显示。
- 趋势可展示。
- 诊断可输出。

## 5. 交付物

- 样板工程规格。
- 样板页面清单。
- 样板点表。
- 样板数据源。
- 验证清单。
