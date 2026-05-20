> Status: scoped-reference
> 本文档为特定功能的 PRD 或设计参考，不作为当前产品或技术架构事实源。
> 如与 canonical 架构冲突，请以以下文档为准：
> - `docs/00-project/documentation-index.md`
> - `docs/01-product/business-architecture.md`
> - `docs/03-architecture/technical-architecture.md`
> - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`

# 华颜 V1.0.0.0 共享资源体系

## 1. 资源分层

华颜共享资源体系分为三层：

| 层级 | 说明 | 路径 |
| --- | --- | --- |
| 共享资源层 | 所有 Designer / Runtime 共用的正式资源 | `shared/resources/` |
| 组件资源层 | 组件内部自带的默认资源 | 组件 QML 内联定义 |
| 工程资源层 | 用户工程中引用的自定义资源 | 工程文件内路径 |

**硬规则**：Designer 和 Runtime 不得各自维护一套独立资源路径。所有正式资源必须来自 `shared/resources/`。

## 2. 资源主路径

```
shared/resources/
├── icons/            # 通用图标（ic_*.svg）
├── images/           # 图片资源（img_*.png）
├── illustrations/    # 插画资源（illus_*.svg）
├── placeholders/     # 占位图（ph_*.svg）
├── backgrounds/      # 背景资源（bg_*.svg / bg_*.png）
├── devices/          # 工业设备图标（dev_*.svg）
└── process/          # 流程辅助资源（proc_*.svg）
```

## 3. 命名规范

| 前缀 | 类别 | 示例 |
| --- | --- | --- |
| `ic_` | 通用图标 | `ic_alarm.svg`、`ic_settings.svg` |
| `img_` | 图片 | `img_editor_background.png` |
| `illus_` | 插画 | `illus_welcome.svg` |
| `ph_` | 占位图 | `ph_video.svg`、`ph_no_data.svg` |
| `bg_` | 背景 | `bg_dark_panel.svg` |
| `dev_` | 设备图标 | `dev_pump.svg`、`dev_motor.svg` |
| `proc_` | 流程资源 | `proc_flow_arrow.svg` |

## 4. 使用方式

### QML 中引用

```qml
// 通过 qrc 前缀引用
source: "qrc:/shared/resources/icons/ic_alarm.svg"
source: "qrc:/shared/resources/devices/dev_pump.svg"
source: "qrc:/shared/resources/placeholders/ph_video.svg"
```

### resources.qrc 注册

所有共享资源必须在顶层 `resources.qrc` 中注册，前缀为 `/`：

```xml
<qresource prefix="/">
    <file>shared/resources/icons/ic_alarm.svg</file>
    <file>shared/resources/devices/dev_pump.svg</file>
    ...
</qresource>
```

### Designer 中映射

Designer 通过 `HyDesignerWindow.qml` 中的 `assetRelativePath()` 函数将组件类型映射到资源路径：

```
devices/  → shared/resources/devices/
process/  → shared/resources/process/
icons/    → shared/resources/icons/
placeholders/ → shared/resources/placeholders/
backgrounds/  → shared/resources/backgrounds/
```

## 5. 资源用途

### 用于组件

| 组件 | 使用资源 |
| --- | --- |
| HyStatusLight | `ic_status_normal.svg`、`ic_status_abnormal.svg` |
| HyAlarmTable | `ic_alarm.svg`、`ic_alarm_ack.svg` |
| IndustrialVideoTile | `ph_video.svg`、`dev_camera.svg`、`ic_alarm.svg`、`ic_status_normal.svg` |
| IndustrialSiloUnit | `dev_silo.svg` |
| IndustrialEquipmentBlock | `dev_crusher.svg` |
| IndustrialConveyorSegment | `dev_conveyor.svg` |
| IndustrialFlowConnector | `proc_flow_arrow.svg` |
| IndustrialTrendPanel | `proc_flow_arrow.svg` |

### 用于样例

| 样例 | 使用资源 |
| --- | --- |
| conveyor-line-monitoring | `dev_conveyor.svg`、`dev_crusher.svg`、`dev_silo.svg` |
| pump-station-monitoring | `dev_pump.svg`、`dev_motor.svg`、`dev_valve.svg` |
| silo-storage-monitoring | `dev_silo.svg`、`dev_conveyor.svg` |
| video-joint-monitoring | `dev_camera.svg`、`ic_alarm.svg`、`ic_status_normal.svg`、`ph_video.svg` |
| power-environment-monitoring | `dev_fan.svg`、`dev_gauge.svg`、`dev_sensor.svg` |

### 用于占位

| 占位资源 | 用途 |
| --- | --- |
| `ph_video.svg` | 视频信号丢失或无信号占位 |
| `ph_trend_bg.svg` | 趋势图背景占位 |
| `ph_no_data.svg` | 无数据状态占位 |
| `ph_empty_alarm.svg` | 告警空状态占位 |
| `ph_empty_page.svg` | 页面空状态占位 |

## 6. 资源维护规则

1. 新增资源必须放入 `shared/resources/` 下对应子目录。
2. 新增资源必须遵循命名规范。
3. 新增资源必须在 `resources.qrc` 中注册。
4. 禁止 Designer / Runtime 各自维护资源副本。
5. 禁止使用深层相对路径引用资源。
6. 禁止提交未授权、低质量、带个人信息的图片。
