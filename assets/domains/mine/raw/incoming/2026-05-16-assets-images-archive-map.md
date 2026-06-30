# 煤矿综采素材分析归档图谱｜assets/images

> Status: archive-map / raw-intake classified / authorized-project  
> Source path: `assets/images/`  
> Related issue: #229  
> Source status: authorized-project  
> Runtime usage: blocked by default; P0 candidates require review

本文件是对 `assets/images/` 这批煤矿综采相关高保真素材的分类归档图谱。它不是简单登记，而是为后续素材分批进入 `assets/industrial/mine/` 规范目录、Runtime 样例和 QML 接入建立可审查依据。

根据 #229 Project Owner 补充裁决，本批素材来自已授权项目，可继续进入 Huayan 素材归档与筛选流程；但是否进入正式 release 目录、Runtime、`resources.qrc`，仍需按素材质量、用途、体积、命名规范、运行时价值和模型驱动一致性分批审核。

---

## 1. 总体归档判断

这批素材混合了以下类型：

```text
设备图元
设备状态图
场景背景
运行态按钮
状态/告警/操作图标
泵站/液压系统图元
供配电/组合开关图元
皮带/转载/破碎/运输系统图元
GIF 动效
旧系统 UI 切片
图标包 / 编号素材
```

总体归档策略：

```text
assets/images/ 保持 legacy raw source。
assets/industrial/mine/raw/incoming/ 保留登记与归档图谱。
授权状态统一标记 authorized-project。
不在本 PR 批量移动 658 个二进制文件。
不在本 PR 接入 Runtime / qrc / QML。
后续按 P0 / P1 / P2 分批筛选 release 候选。
```

---

## 2. 归档目录决策表

| 归档组 | 源路径特征 | 建议目标目录 | 优先级 | 当前准入结论 |
|---|---|---|---|---|
| 综采主设备 | `shearer/`, `caimeiji*`, `support/`, `scu*`, `yeyazhijia*`, `zhijia*` | `images/equipment/`, `symbols/shearer/`, `symbols/hydraulic-support/` | P0 | release 候选，需逐项筛选 |
| 三机运输系统 | `trans/`, `conveyor*`, `belt*`, `pidai/`, `loader*`, `crusher*` | `images/equipment/`, `symbols/scraper-conveyor/`, `symbols/belt-conveyor/` | P0 | release 候选，GIF 需分级 |
| 状态/告警/操作图标 | `alert*`, `warning_led*`, `online_state*`, `offline_state*`, `start*`, `stop*`, `reset*`, `on*`, `off*` | `icons/status/`, `icons/alarm/`, `icons/action/` | P0 | 需统一 Huayan Token |
| 泵站液压系统 | `pump/`, `liquid-*`, `emulsion*`, `waterpump*`, `shuibeng*`, `yebeng*` | `images/equipment/`, `symbols/pump-station/` | P1 | 适合后续泵站样例 |
| 供配电系统 | `power-*`, `mobile_sub/`, `combswitch/`, `frquency/`, `bianpinqi*` | `images/equipment/`, `symbols/power-supply/` | P1 | 适合后续供配电样例 |
| 背景/场景 | `beijing/`, `bg*`, `xinzeng/back-ground-*`, `titleBack*`, `transBack*` | `images/backgrounds/`, `images/reference/` | P1 | 需筛选，旧系统装饰进入 reference |
| 视频/摄像头 | `cameraIcon*`, `scanner*`, `viewer*`, `tubiao/camera*` | `symbols/camera-video/`, `icons/equipment/` | P1 | 可作为视频点位候选 |
| 旧系统 UI 切片 | `normalBtn*`, `hoverBtn*`, `pressBtn*`, `bg_card*`, `bg_data*`, `titleStyle*` | `images/reference/` | P2 | 不建议直接 Runtime |
| GIF 动效 | `*.gif`, `pidai/*.gif`, `*_running.gif` | `raw/incoming/animation/` | P2 / P0 conditional | 按 A/B/C 分级 |
| 图标包 / 编号素材 | `number/style1/*`, `tubiao/*.svg`, `R-C.jfif` | `raw/third-party/` 或 `icons/*` | P2 | 需单独标记和筛选 |

---

## 3. P0 资产组：优先整理

### 3.1 采煤机 Shearer

源路径模式：

```text
assets/images/shearer/*.png
assets/images/shearer*.png
assets/images/caimeiji*.png
assets/images/xinzeng/meiji.png
assets/images/xinzeng/shearer-*.png
```

建议目标目录：

```text
assets/industrial/mine/images/equipment/
assets/industrial/mine/symbols/shearer/
```

建议命名：

```text
img_shearer_running_v1__authorized-project.png
img_shearer_offline_v1__authorized-project.png
img_shearer_warning_v1__authorized-project.png
sym_shearer_side_v1__authorized-project.svg
```

模型驱动要求：必须能挂接到 `DeviceModel: Shearer`，并支持 `normal / warning / alarm / offline / maintenance` 状态叠加。

---

### 3.2 液压支架 Hydraulic Support / SCU

源路径模式：

```text
assets/images/support/*.png
assets/images/support*.png
assets/images/scu*.png
assets/images/scu-support*.png
assets/images/yeyazhijia*.png
assets/images/xinzeng/zhijia*.png
assets/images/tubiao/zhijia*.png
```

建议目标目录：

```text
assets/industrial/mine/images/equipment/
assets/industrial/mine/symbols/hydraulic-support/
```

建议命名：

```text
img_hydraulic_support_running_v1__authorized-project.png
img_hydraulic_support_offline_v1__authorized-project.png
img_hydraulic_support_interference_v1__authorized-project.png
img_support_controller_online_v1__authorized-project.png
```

模型驱动要求：必须能对应支架编号、压力状态、数据质量和告警状态，不允许只是静态阵列贴图。

---

### 3.3 刮板 / 转载 / 破碎 / 皮带运输

源路径模式：

```text
assets/images/trans/*.png
assets/images/trans-*.png
assets/images/conveyor*.png
assets/images/belt*.png
assets/images/pidai/*.gif
assets/images/loader*.png
assets/images/crusher*.png
assets/images/xinzeng/guabanji*.png
```

建议目标目录：

```text
assets/industrial/mine/images/equipment/
assets/industrial/mine/symbols/scraper-conveyor/
assets/industrial/mine/symbols/belt-conveyor/
assets/industrial/mine/raw/incoming/animation/
```

建议命名：

```text
img_scraper_conveyor_running_v1__authorized-project.png
img_scraper_conveyor_offline_v1__authorized-project.png
img_belt_conveyor_running_v1__authorized-project.png
img_belt_conveyor_offline_v1__authorized-project.png
img_loader_running_v1__authorized-project.png
img_material_processor_running_v1__authorized-project.png
```

模型驱动要求：运行方向、启停、跑偏、堵塞、急停、离线必须由 Runtime 状态流驱动。

---

## 4. P1 资产组：第二批整理

### 4.1 泵站 / 液压系统

源路径模式：

```text
assets/images/pump/*
assets/images/liquid-*
assets/images/emulsion*
assets/images/waterpump*
assets/images/shuibeng*
assets/images/yebeng*
assets/images/zengyabeng*
assets/images/loopback_filter_station.png
```

建议命名：

```text
img_emulsion_pump_online_v1__authorized-project.png
img_water_pump_online_v1__authorized-project.png
img_filter_station_v1__authorized-project.png
```

归档结论：适合后续泵站或液压系统样例，不是综采主画面第一优先级。

### 4.2 供配电 / 组合开关 / 变频器

源路径模式：

```text
assets/images/power-*
assets/images/mobile_sub/*
assets/images/combswitch/*
assets/images/frquency/*
assets/images/bianpinqi.png
assets/images/combination_switch*.png
```

建议命名：

```text
img_mobile_substation_online_v1__authorized-project.png
img_combination_switch_on_v1__authorized-project.png
img_frequency_converter_running_v1__authorized-project.png
```

归档结论：适合后续供配电 Runtime 样例，不建议混入综采主画面第一版。

---

## 5. GIF 动效分级归档

### A 类：raw/reference 保留

所有 GIF 可先保留为参考：

```text
assets/industrial/mine/raw/incoming/animation/
```

用途：旧系统行为归档、动效意图参考、后续 QML / 序列帧 / spritesheet 复刻依据。

### B 类：Runtime 临时候选

仅允许少量、小尺寸、低帧数、关键业务状态 GIF 进入候选池：

```text
皮带运行
刮板机运行
采煤机动作提示
告警闪烁状态
```

条件：单文件体积可控、运行时数量受控、不同时大量播放、必须有性能验证、必须可被模型状态驱动。

### C 类：不进入 Runtime

```text
大尺寸背景动效
长时间复杂循环
无业务状态含义的装饰动效
来源或用途不清晰的动效
旧系统 UI 切片类动效
```

正式 Runtime 模板优先使用 QML 状态动画、序列帧、spritesheet 或静态图 + QML 状态变化；第一阶段不强制 1:1 复刻旧 GIF。

---

## 6. 第一批建议 release 候选素材

> 以下是最值得人工预览、裁剪、重命名、压缩和模型绑定确认的候选，不代表已准入 Runtime。

```text
assets/images/shearer/shearer_on.png
assets/images/shearer/shearer_offline.png
assets/images/shearer/shearer_online.png
assets/images/support/support_on.png
assets/images/support/support_off.png
assets/images/support/support_interference.png
assets/images/trans/conveyor_on.png
assets/images/trans/conveyor_off.png
assets/images/trans/belt_on.png
assets/images/trans/belt_off.png
assets/images/trans/loader_on.png
assets/images/trans/crusher_onLine.png
assets/images/pump/emulsion_pump_onLine.png
assets/images/pump/water_pump_onLine.png
assets/images/mobile_sub/mobile_substation_new_online.png
assets/images/tubiao/camera.png
assets/images/online_state.png
assets/images/offline_state.png
assets/images/start.png
assets/images/stop.png
assets/images/reset.png
```

---

## 7. 模型驱动一致性检查

每个 release 候选素材必须补充以下映射：

```text
source: assets/images/shearer/shearer_on.png
target: assets/industrial/mine/images/equipment/img_shearer_running_v1__authorized-project.png
category: equipment/shearer
state: running
source_status: authorized-project
model_binding: DeviceModel.Shearer.status == running
runtime_allowed: false / true
runtime_temp_allowed: false / true
qrc_allowed: false / true
review_issue: #xxx
```

检查表：

| 检查项 | 要求 |
|---|---|
| ProjectDocument | 是否能挂接到 scene / page / component / asset 引用 |
| DeviceModel | 是否对应明确设备类型 |
| TagModel | 是否有可绑定 Tag 或数据质量状态 |
| DataFlow | 是否能表达 source → target 或被数据流状态驱动 |
| EventFlow | 是否存在点击、双击、ACK、打开详情、打开视频等交互事件 |
| AlarmState | 是否能表达 normal / warning / alarm / offline / maintenance |
| TrendService | 是否不干扰趋势数据表达，或能与趋势观察联动 |
| Runtime State | 是否受 Runtime 状态控制，而不是孤立静态贴图 |
| QML Overlay | 是否支持状态叠加，不把状态写死在图片里 |
| Resource Policy | 是否符合 qrc / assets 路径 / 文件大小 / 性能要求 |

准入结论：

```text
pass：可进入 release 候选
conditional：可作为 raw/reference 或临时 Runtime 验证
blocked：不得进入 Runtime
```

---

## 8. 当前归档完成度

| 项目 | 状态 |
|---|---|
| 识别素材来源批次 | done |
| 接收 Project Owner 授权裁决 | done |
| 建立 raw intake 登记 | done |
| 按业务域分类 | done |
| 给出目标目录 | done |
| 给出命名映射规则 | done |
| 给出 P0/P1/P2 优先级 | done |
| 写入 GIF 分级准入策略 | done |
| 写入模型驱动一致性检查 | done |
| 批量搬运二进制文件 | not done，需后续 Issue 分批执行 |
| 加入 resources.qrc | not done，需 release 审核 |
