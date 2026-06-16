# 煤矿行业套件

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #679、#699

煤矿行业套件是 Huayan 面向煤矿综采、综掘、运输、排水、供电、通风、通讯视频融合等场景提供的行业资产包。

该套件基于统一 ProjectDocument、PageModel、ComponentModel、TagModel、DataSourceModel、BindingModel、ActionModel、AlarmModel、TrendModel 构建。

## 1. 套件组成

| 组成 | 目录 | 规格 |
|---|---|---|
| Scenario Pack | `scenarios/` | 面向煤矿具体场景的页面、标签、绑定、动作、报警和趋势组合。 |
| Device Pack | `device-packs/` | 面向设备类型的组件、点位、状态、报警和动作模板。 |
| Integration Pack | `integration-packs/` | 面向协议、系统和数据源的接入模板。 |
| Demo Package | `demo-package/` | 面向演示、验收和培训的样板工程规格。 |
| Delivery | `delivery/` | 面向交付验证和移交的清单。 |

## 2. 母版约束

| 文档 | 作用 |
|---|---|
| `../_template/pack-template.md` | Scenario、Device、Integration、Demo、Delivery 的统一 Pack 模板。 |
| `tag-naming.md` | 煤矿套件 Tag 命名规范。 |
| `demo-package/coal-mining-longwall-demo-project.md` | 煤矿综采样板工程 ProjectDocument 说明。 |

## 3. 首批场景包

| 场景包 | 技术映射 |
|---|---|
| `scenarios/README.md` | 场景包索引与复用边界。 |
| `scenarios/longwall-face.md` | PageModel、TagModel、BindingModel、ActionModel、AlarmModel、TrendModel。 |
| `scenarios/belt-conveyor.md` | Device Pack 组合、AlarmModel、TrendModel、ActionModel。 |
| `scenarios/pump-room.md` | DataSourceModel、TagModel、BindingModel、AlarmModel、TrendModel。 |
| `scenarios/substation.md` | TagModel、TrendModel、AlarmModel、诊断模板。 |
| `scenarios/communication-video.md` | Integration Pack、ActionModel、PageModel、诊断模板。 |

## 4. 首批设备包

| 设备包 | 技术映射 |
|---|---|
| `device-packs/README.md` | 设备包索引与复用边界。 |
| `device-packs/shearer.md` | ComponentModel、TagModel、BindingModel、TrendModel。 |
| `device-packs/belt-conveyor.md` | ComponentModel、TagModel、AlarmModel、ActionModel。 |
| `device-packs/pump.md` | ComponentModel、TagModel、BindingModel、ActionModel。 |
| `device-packs/camera.md` | ComponentModel、TagModel、ActionModel、Integration Pack。 |
| `device-packs/speaker-phone.md` | ComponentModel、TagModel、ActionModel、Integration Pack。 |
| `device-packs/sensor.md` | TagModel、AlarmModel、TrendModel。 |

## 5. 首批接入包

| 接入包 | 技术映射 |
|---|---|
| `integration-packs/mock.md` | Mock DataSourceModel、样板数据、质量状态。 |
| `integration-packs/modbus-tcp.md` | Modbus TCP DataSourceModel、寄存器映射、质量映射。 |
| `integration-packs/mqtt.md` | MQTT DataSourceModel、主题映射、事件输入。 |
| `integration-packs/video-platform.md` | 视频平台状态、摄像头状态、画面联动。 |

## 6. 套件边界

煤矿行业套件提供工业应用建模、运行展示、报警趋势、动作联动、诊断和交付资产。现场控制系统、生产调度系统和行业业务系统通过集成方式接入。
