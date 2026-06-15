# 煤矿行业套件 ProjectDocument 映射样例

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #699

本文定义煤矿行业套件如何组织为 Huayan ProjectDocument。本文为结构样例，不承载真实工程文件。

## 1. ProjectDocument 结构

```text
ProjectDocument
  project
  pages
  components
  tags
  dataSources
  bindings
  actions
  alarms
  trends
  diagnostics
  delivery
```

## 2. project

| 字段 | 示例 |
|---|---|
| `id` | `coal-mining-longwall-demo` |
| `name` | `煤矿综采工作面样板工程` |
| `suite` | `coal-mining` |
| `scenario` | `longwall-face` |
| `version` | `0.1.0` |

## 3. pages

| PageModel | 来源 |
|---|---|
| `coal.longwall.overview` | `scenarios/longwall-face.md` |
| `coal.belt.overview` | `scenarios/belt-conveyor.md` |
| `coal.pumpRoom.overview` | `scenarios/pump-room.md` |
| `coal.substation.overview` | `scenarios/substation.md` |
| `coal.commVideo.overview` | `scenarios/communication-video.md` |
| `coal.diagnostics` | Core Kit |

## 4. components

| ComponentModel | 来源 |
|---|---|
| `coal.device.shearer` | `device-packs/shearer.md` |
| `coal.device.beltConveyor` | `device-packs/belt-conveyor.md` |
| `coal.device.pump` | `device-packs/pump.md` |
| `coal.device.camera` | `device-packs/camera.md` |
| `coal.device.speakerPhone` | `device-packs/speaker-phone.md` |
| `coal.device.sensor` | `device-packs/sensor.md` |

## 5. tags

TagModel 按 `tag-naming.md` 组织。示例：

```text
coal.longwall.production.shearer.position
coal.longwall.production.shearer.running
coal.longwall.production.scraper.current
coal.belt.transport.main001.running
coal.pumpRoom.drainage.pump01.pressure
coal.substation.power.feeder01.current
coal.video.comm.camera01.online
coal.voice.comm.phone01.online
```

## 6. dataSources

| DataSourceModel | 来源 |
|---|---|
| `mock.coal.longwall` | `integration-packs/mock.md` |
| `modbus.coal.gateway01` | `integration-packs/modbus-tcp.md` |
| `mqtt.coal.edge` | `integration-packs/mqtt.md` |
| `video.coal.platform` | `integration-packs/video-platform.md` |

## 7. bindings

| BindingModel | 示例 |
|---|---|
| 位置绑定 | `coal.longwall.production.shearer.position -> shearer.x` |
| 状态绑定 | `coal.belt.transport.main001.running -> beltConveyor.state` |
| 质量绑定 | `coal.video.comm.camera01.quality -> camera.quality` |

## 8. actions

| ActionModel | 示例 |
|---|---|
| 页面导航 | 点击设备进入详情页面。 |
| 弹窗 | 点击设备打开详情弹窗。 |
| 视频窗口 | 点击摄像头打开视频窗口。 |
| 趋势跳转 | 点击模拟量打开趋势页面。 |

## 9. alarms

| AlarmModel | 示例 |
|---|---|
| 设备状态提示 | `device.fault == true` |
| 数据质量提示 | `device.quality != good` |
| 环境量提示 | `sensor.alarm == true` |

## 10. trends

| TrendModel | 示例 |
|---|---|
| 采煤机趋势 | position、current、speed |
| 皮带趋势 | current、temperature、speed |
| 泵房趋势 | pressure、flow、level |
| 变电所趋势 | voltage、current、temperature |

## 11. delivery

交付包引用：

- `demo-package/longwall-demo.md`
- `delivery/validation-checklist.md`
