# 煤矿场景工业素材目录

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-16

## 目录结构

```
assets/industrial/mine/
  README.md                  本文档
  icons/                     设备/状态/告警/操作图标（SVG 优先）
    equipment/               设备图标（采煤机、液压支架、皮带机等）
    status/                  状态图标（运行、停止、故障、待机）
    alarm/                   告警图标（一级告警、二级告警、提示）
    action/                  操作图标（启动、停止、复位、确认）
    navigation/              导航图标（页面切换、返回、缩放）
  images/                    场景/设备/背景图片（PNG/WebP）
    equipment/               设备实拍或渲染图
    scenes/                  全景场景图（综采面、皮带巷、变电所等）
    backgrounds/             运行时背景底图
    reference/               设计参考图（不用于运行时）
  symbols/                   煤矿专用设备符号（SVG 线图）
    shearer/                 采煤机
    hydraulic-support/       液压支架
    scraper-conveyor/        刮板输送机
    belt-conveyor/           带式输送机（主运皮带）
    pump-station/            泵站/排水泵房
    air-compressor/          压风机/空压机
    power-supply/            供电/变配电
    ventilation-gas/         通风瓦斯
    camera-video/            摄像头/视频联动
  raw/                       原始/未处理素材（不用于运行时）
    incoming/                刚接收待分类
    licensed/                已确认许可的第三方素材
    third-party/             未确认许可的第三方素材（标注来源）
```

## 命名规则

### 通用格式

```
{prefix}_{subject}_{variant}_v{version}.{ext}
```

### 前缀对照

| 前缀 | 用途 |
|------|------|
| `mine_` | 煤矿场景通用 |
| `icon_` | 图标类（SVG） |
| `img_`  | 图片类（PNG/WebP） |
| `sym_`  | 设备符号（SVG 线图） |

### 示例

| 文件名 | 说明 |
|--------|------|
| `mine_shearer_front_v1.svg` | 采煤机正面视图 |
| `mine_belt_conveyor_running_v1.png` | 皮带机运行状态 |
| `icon_status_running_v1.svg` | 运行状态图标 |
| `sym_hydraulic_support_v1.svg` | 液压支架符号 |

## 推荐格式

| 类型 | 格式 | 说明 |
|------|------|------|
| 图标 | SVG | 矢量，可缩放，支持主题色 |
| 设备渲染图 | PNG | 透明背景，不小于 256x256 |
| 场景图 | PNG / WebP | WebP 优先，压缩比高 |
| 符号线图 | SVG | 单色线图，便于着色 |

## License / 来源登记

所有素材必须注明来源和许可类型。来源不明或未授权素材不得提交。

### 来源标签

素材文件命名时可附加来源标记：

```
{base_name}__{source}.{ext}
```

例如：`mine_shearer_front_v1__manufacturer.svg`

### 许可类型

| 类型 | 说明 |
|------|------|
| `CC0` | 公有领域，无限制 |
| `CC-BY` | 署名即可 |
| `CC-BY-SA` | 署名 + 相同方式共享 |
| `proprietary` | 已购买商业许可 |
| `unknown` | 来源不明（不允许用于运行时） |

## 尺寸建议

| 用途 | 最小尺寸 | 推荐尺寸 |
|------|----------|----------|
| 图标（SVG） | 24x24 | 48x48 viewBox |
| 设备小图 | 64x64 | 128x128 |
| 设备大图 | 256x256 | 512x512 |
| 场景全景图 | 1920x1080 | 3840x2160 |
| 背景底图 | 1920x1080 | 与 Runtime 分辨率一致 |

## QML / Runtime 使用建议

1. SVG 图标通过 `Image` + 主题色方式使用，不直接硬编码颜色。
2. PNG 图片应避免超大分辨率（单图不超过 2MB）。
3. 符号线图通过 `Image` 加载后，通过 `ColorOverlay` 或 ShaderEffect 着色。
4. 运行时素材在进入 `resources.qrc` 前，应先在当前目录验证。

## resources.qrc 准入规则

素材进入 `resources.qrc` 需满足以下条件：

1. 已在当前目录至少存在一个 Release 版本。
2. 命名符合本 README 规范。
3. 来源与许可已登记。
4. 已通过 Project Owner 审核。
5. 通过单独的 GitHub Issue 审批，不混入功能 PR。

## 禁止事项

- 禁止提交未授权第三方商业素材。
- 禁止提交大文件（单文件 > 10MB）未在 Issue 中说明。
- 禁止将 `raw/` 目录中的素材直接用于运行时。
- 禁止在无来源信息的情况下使用素材。
- 禁止在非工业资产 Issue 中混入素材修改。
