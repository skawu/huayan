# 煤矿综采高保真素材归档登记｜assets/images intake

> Status: raw-intake / pending license review  
> Source path: `assets/images/`  
> Intake date: 2026-05-16  
> Related issue: #229  
> Runtime usage: not allowed before review

本文件用于登记 Project Owner 新增的一批煤矿综采相关高保真素材。该批素材已放入仓库 `assets/images/`，数量较大，包含设备图元、场景背景、运行态按钮、状态/告警/操作图标、GIF 动效、泵站/供配电/运输系统素材以及旧系统 UI 切片。

根据 `assets/industrial/mine/README.md`，当前批次先作为 raw intake 处理，不能直接进入 Runtime、不能直接加入 `resources.qrc`，也不能作为正式 release 资产使用。

---

## 1. 本批素材当前状态

```text
source: assets/images/
status: raw-intake
license: unknown / pending Project Owner confirmation
runtime_allowed: false
qrc_allowed: false
release_allowed: false
review_required: true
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

原因：

1. 大量文件未按 Huayan 资产命名规范命名。
2. 素材来源和授权状态尚未逐项确认。
3. 存在 PNG / JPG / JFIF / BMP / GIF / SVG 等多种格式。
4. 存在旧系统 UI 切片、动效、第三方或来源不明图标包。
5. Runtime 应使用模型驱动素材，不允许静态贴图堆页面。

---

## 3. 当前禁止事项

在 Project Owner 完成授权裁决前，禁止：

```text
将 assets/images/* 直接移动到 release 目录
将 assets/images/* 加入 resources.qrc
在 Runtime 页面直接引用 assets/images/*
将 GIF 直接作为 Runtime 动效
将旧系统 UI 按钮切片直接作为 Huayan 组件
将来源不明图标包作为开源仓库正式资产
```

---

## 4. 后续准入条件

每个素材从 raw 进入 release 前，必须补齐：

```text
source_owner:
source_url_or_origin:
license_type:
license_note:
category:
state:
model_binding:
runtime_allowed:
qrc_allowed:
review_issue:
approved_by:
approved_at:
```

---

## 5. 本轮完成定义

本轮 PR 完成后，仅视为完成：

- 对 `assets/images/` 原始素材批次建立正式 raw intake 登记。
- 明确当前批次不能直接进入 Runtime / qrc / release。
- 为后续分批授权、命名、迁移和 QML 接入提供依据。

本轮 PR 不完成：

- 不批量移动 658 个二进制文件。
- 不压缩、裁剪、抠图。
- 不接入 Runtime。
- 不修改 `resources.qrc`。
- 不修改业务代码。
