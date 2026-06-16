# Industry Suite Pack Template

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: YYYY-MM-DD
> Pair: N/A
> Issue: #<issue>

本文定义行业套件 Pack 的最小模板。适用于 Scenario Pack、Device Pack、Integration Pack、Demo Package 和 Delivery Checklist。

使用本模板时，只保留与当前 Pack 类型有关的章节。不要为了套用模板而创建多余文件。

## 1. Pack 定位

说明该 Pack 的职责、适用范围、复用边界和消费者。

| 项 | 内容 |
|---|---|
| Pack 类型 | Scenario / Device / Integration / Demo / Delivery |
| 所属行业套件 | `<suite-name>` |
| 主要消费者 | Product / Runtime / Designer / Examples / Tests |
| 是否需要单独文件 | Yes / No |

## 2. 技术映射

| Pack 类型 | 主要技术对象 |
|---|---|
| Scenario Pack | PageModel、ComponentModel references、TagModel group、BindingModel、ActionModel、AlarmModel、TrendModel |
| Device Pack | ComponentModel、TagModel、BindingModel、ActionModel、AlarmModel、TrendModel、Diagnostics |
| Integration Pack | DataSourceModel、Tag source mapping、Quality mapping、Diagnostics |
| Demo Package | ProjectDocument、PageModel、TagModel、DataSourceModel、BindingModel、ActionModel、AlarmModel、TrendModel |
| Delivery Checklist | ProjectDocument、PageModel、ComponentModel、TagModel、DataSourceModel、BindingModel、ActionModel、AlarmModel、TrendModel |

## 3. 内容结构

按需保留以下小节。

### 3.1 Scenario Pack

- 场景页面。
- 场景组件组合。
- 场景 Tag 分组。
- 引用的 Device Pack。
- 引用的 Integration Pack。
- 场景级 Binding / Action / Alarm / Trend。

### 3.2 Device Pack

- 设备图元。
- 设备标准 Tag。
- ComponentModel 属性。
- BindingModel 模板。
- ActionModel 模板。
- AlarmModel 模板。
- TrendModel 模板。
- Diagnostics 模板。

### 3.3 Integration Pack

- DataSourceModel。
- Tag source mapping。
- Quality mapping。
- Timeout policy。
- Diagnostics policy。

### 3.4 Demo Package

- ProjectDocument 样板工程引用。
- PageModel 清单。
- 样板 Tag。
- 样板 DataSource。
- Binding / Action / Alarm / Trend 样例。
- 验证目标。

### 3.5 Delivery Checklist

- 模型验证。
- 运行验证。
- 套件验证。
- 交付验证。

## 4. 减法规则

- 能并入 suite 入口的内容，不单独成文。
- 能并入 Scenario Pack 的设备组合，不拆 Device Pack。
- 没有真实接入需求，不拆 Integration Pack。
- 没有可加载样板工程，不创建 Demo Package。
- 没有交付动作，不创建 Delivery Checklist。

## 5. 交付物

列出本 Pack 最终交付物。只列真实消费者会使用的内容。
