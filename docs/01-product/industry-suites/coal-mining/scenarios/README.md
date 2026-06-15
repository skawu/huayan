# 煤矿 Scenario Pack 索引

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #699

本文定义煤矿行业套件的场景包索引和复用边界。

## 1. 场景包清单

| 场景包 | 职责 | 主要技术对象 |
|---|---|---|
| `longwall-face.md` | 综采工作面页面与场景组合。 | PageModel、TagModel、BindingModel、ActionModel、AlarmModel、TrendModel |
| `belt-conveyor.md` | 皮带运输页面与设备组合。 | PageModel、Device Pack references、AlarmModel、TrendModel |
| `pump-room.md` | 泵房页面与排水相关变量组合。 | PageModel、DataSourceModel、TagModel、TrendModel |
| `substation.md` | 变电所页面与电参量展示。 | PageModel、TagModel、AlarmModel、TrendModel |
| `communication-video.md` | 通讯视频融合页面与联动。 | PageModel、Integration Pack references、ActionModel |

## 2. 复用边界

Scenario Pack 负责场景组合，不重复定义 Device Pack 中的设备通用标签、组件属性和报警模板。

| 内容 | 归属 |
|---|---|
| 页面结构 | Scenario Pack |
| 页面组件组合 | Scenario Pack |
| 设备组件模板 | Device Pack |
| 设备通用 Tag | Device Pack |
| 数据源映射 | Integration Pack |
| 场景动作组合 | Scenario Pack |
| 通用设备动作 | Device Pack |

## 3. Tag 引用规则

场景包引用 `../tag-naming.md` 中的命名规范。场景包只能定义场景级标签组，不改变设备包内的标准属性名称。

## 4. 推广规则

新增场景包必须使用 `_template/scenario-pack.md`。新增场景包必须列出引用的 Device Pack、Integration Pack、ActionModel、AlarmModel 和 TrendModel。
