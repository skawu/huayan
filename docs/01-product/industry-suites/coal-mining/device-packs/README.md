# 煤矿 Device Pack 索引

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #699

本文定义煤矿行业套件的设备包索引和复用边界。

## 1. 设备包清单

| 设备包 | 职责 | 主要技术对象 |
|---|---|---|
| `shearer.md` | 采煤机组件、标签、绑定、趋势模板。 | ComponentModel、TagModel、BindingModel、TrendModel |
| `belt-conveyor.md` | 皮带机组件、标签、报警、动作模板。 | ComponentModel、TagModel、AlarmModel、ActionModel |
| `pump.md` | 水泵组件、标签、绑定、动作模板。 | ComponentModel、TagModel、BindingModel、ActionModel |
| `camera.md` | 摄像头组件、标签、视频动作模板。 | ComponentModel、TagModel、ActionModel、DataSourceModel |
| `speaker-phone.md` | 扩音电话组件、标签、通讯动作模板。 | ComponentModel、TagModel、ActionModel、DataSourceModel |
| `sensor.md` | 传感器标签、报警、趋势模板。 | TagModel、AlarmModel、TrendModel |

## 2. 复用边界

Device Pack 负责定义设备级通用资产。Scenario Pack 只引用设备包，不复制设备包内的通用标签和组件属性。

| 内容 | 归属 |
|---|---|
| 设备组件属性 | Device Pack |
| 设备标准 Tag | Device Pack |
| 设备状态显示 | Device Pack |
| 设备通用动作 | Device Pack |
| 设备通用报警 | Device Pack |
| 页面布局组合 | Scenario Pack |
| 数据源字段映射 | Integration Pack |

## 3. 命名规则

设备包 Tag 必须符合 `../tag-naming.md`。

设备包使用局部模板名，场景包实例化时再映射为完整路径。

## 4. 推广规则

新增设备包必须使用 `_template/device-pack.md`。新增设备包必须声明 ComponentModel、TagModel、BindingModel、ActionModel、AlarmModel、TrendModel 中的适用对象。
