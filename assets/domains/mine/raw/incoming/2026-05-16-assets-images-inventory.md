# 煤矿综采高保真素材归档登记｜assets/images intake

> Status: raw-intake / authorized-project / pending release review  
> Source path: `assets/images/`  
> Intake date: 2026-05-16  
> Related issue: #229  
> Runtime usage: blocked by default; P0 GIF may enter temporary Runtime validation only after review

本文件用于登记 Project Owner 新增的一批煤矿综采相关高保真素材。该批素材已放入仓库 `assets/images/`，数量较大，包含设备图元、场景背景、运行态按钮、状态/告警/操作图标、GIF 动效、泵站/供配电/运输系统素材以及旧系统 UI 切片。

根据 #229 Project Owner 补充裁决：本批煤矿综采素材来自已授权项目，可继续进入 Huayan 素材归档与筛选流程；仍需保留来源登记，统一标记为 `authorized-project`。是否进入正式 release 目录、Runtime、`resources.qrc`，仍需按素材质量、用途、体积、命名规范、运行时价值和模型驱动一致性分批筛选。

---

## 1. 本批素材当前状态

```text
source: assets/images/
source_status: authorized-project
status: raw-intake
license: authorized-project / pending per-asset release review
runtime_allowed: false by default
runtime_temp_allowed: only for reviewed P0 GIF candidates
qrc_allowed: false before release review
release_allowed: false before per-asset review
review_required: true
related_issue: #229
```

---

## 2. 归档结论

```text
assets/images/ 作为 legacy raw source 保留。
assets/industrial/mine/raw/incoming/ 作为本批素材的规范化登记入口。
当前 PR 只做分析归档，不批量迁移二进制素材。
当前 PR 不修改 resources.qrc。
当前 PR 不接入 Runtime / Designer。
当前 PR 不修改 QML / C++ / CMake。
```

已调整口径：

1. 不再将整批素材按“来源不明”整体阻断。
2. 全批标记为 `authorized-project`。
3. 仍需对第三方图标包、旧系统 UI 切片、GIF 动效、JPG/JFIF/BMP 等逐类筛选。
4. 进入 Runtime 的素材必须服务于 ProjectDocument / DataFlow / EventFlow / AlarmState / TrendService。
5. 禁止静态贴图堆页面。

---

## 3. 当前禁止事项

在完成分批 release review 前，禁止：

```text
将 assets/images/* 直接移动到 release 目录
将 assets/images/* 直接加入 resources.qrc
在 Runtime 页面直接引用 assets/images/*
将旧系统 UI 按钮切片直接作为 Huayan 组件
将来源不明或图标包类资源无脑进入 Runtime
将大型 / 长循环 / 装饰性 GIF 直接进入 Runtime
```

---

## 4. GIF 动效分级准入策略

### A 类：raw/reference 保留

所有 GIF 可先保留为参考素材：

```text
assets/industrial/mine/raw/incoming/animation/
```

用途：

1. 动效参考。
2. 旧系统行为归档。
3. 后续 QML / 序列帧 / spritesheet 复刻依据。

### B 类：Runtime 临时候选

仅允许少量、小尺寸、低帧数、关键业务状态 GIF 进入候选池，例如：

```text
皮带运行
刮板机运行
采煤机动作提示
告警闪烁状态
```

准入条件：

```text
单文件体积可控
运行时数量受控
不同时大量播放
必须有性能验证
必须可被模型状态驱动
必须可被后续 QML / 序列帧 / spritesheet / 静态状态图替代
```

### C 类：不进入 Runtime

以下 GIF 不进入 Runtime：

```text
大尺寸背景动效
长时间复杂循环
无业务状态含义的装饰动效
来源或用途不清晰的动效
旧系统 UI 切片类动效
```

### 正式模板推荐路线

正式 Runtime 模板优先采用：

```text
QML 状态驱动动画
序列帧
spritesheet
静态图 + QML 状态变化
```

第一阶段不强制 QML 1:1 复刻旧 GIF；对复杂动效要求“业务等效”和“视觉接近”，不要求像素级 1:1。

---

## 5. 后续准入条件

每个素材从 raw 进入 release 前，必须补齐：

```text
source_owner:
source_status: authorized-project
source_url_or_origin:
license_type:
license_note:
category:
state:
model_binding:
runtime_allowed:
runtime_temp_allowed:
qrc_allowed:
review_issue:
approved_by:
approved_at:
```

---

## 6. 模型驱动一致性检查

每个候选素材必须回答以下问题，否则不得进入 Runtime：

| 检查项 | 要求 |
|---|---|
| ProjectDocument | 是否能挂接到工程模型中的 scene / page / component / asset 引用 |
| DeviceModel | 是否对应设备类型，如 Shearer / HydraulicSupport / Conveyor / Pump / Camera |
| TagModel | 是否有可绑定 Tag 或数据质量状态 |
| DataFlow | 是否能表达 source → target，或被数据流状态驱动 |
| EventFlow | 是否存在点击、双击、ACK、打开详情、打开视频等交互事件 |
| AlarmState | 是否能表达 normal / warning / alarm / offline / maintenance |
| TrendService | 是否与趋势观察相关，或不会干扰趋势数据表达 |
| Runtime State | 是否受 Runtime 状态控制，而不是孤立静态贴图 |
| QML Overlay | 是否支持状态叠加，不把状态写死在图片里 |
| Resource Policy | 是否符合 qrc / assets 路径 / 文件大小 / 性能要求 |

准入结论分级：

```text
pass：可进入 release 候选
conditional：可作为 raw/reference 或临时验证
blocked：不得进入 Runtime
```

---

## 7. 本轮完成定义

本轮 PR 完成后，仅视为完成：

- 对 `assets/images/` 原始素材批次建立正式 raw intake 登记。
- 按 #229 补充裁决更新素材授权状态为 `authorized-project`。
- 写入 GIF 分级准入策略。
- 写入模型驱动一致性检查。
- 为后续分批授权、命名、迁移和 QML 接入提供依据。

本轮 PR 不完成：

- 不批量移动 658 个二进制文件。
- 不压缩、裁剪、抠图。
- 不接入 Runtime。
- 不修改 `resources.qrc`。
- 不修改业务代码。
