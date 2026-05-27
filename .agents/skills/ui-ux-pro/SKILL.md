# UI/UX Pro — Huayan 工业界面设计技能

> Status: canonical
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-05-27
> Adapted from: nextlevelbuilder/ui-ux-pro-max-skill (MIT)

## 设计原则

### 1. 工业界面视觉层级

- **第一眼**：操作区（按钮、输入）应有最高视觉权重
- **第二层**：实时数据（仪表、数值、状态指示）
- **第三层**：告警与异常（颜色/闪烁/突出标记）
- **第四层**：导航与辅助信息（路径、时间戳、标签）

### 2. Qt Quick / QML 样式准则

| 原则 | 说明 |
|------|------|
| Rectangle + radius 替代视觉噪声 | QML 无 box-shadow，用 radius + 渐变实现深度 |
| 颜色语义固定 | Alarm=#FF4444, Warning=#FFA500, Normal=#4CAF50, Disabled=#9E9E9E |
| 字体用 Noto Sans SC | Qt 内置支持，工业面板 S/M/L 字号统一 |
| 状态用 Rectangle+color | 优于图片，性能更好 |
| 动画克制 | 仅 transition + Behavior，避免 PropertyAnimation 滥用 |

## 产品类型与布局模式

### SCADA 监控屏幕

```
+--------------------------------------------------+
| [NavBar]  厂区: 3号线  实时状态: 运行中  2026-05-27 |
+--------+-----------------------------------------+
| 导航树  |  工艺流程编辑器 / 实时数据面板              |
| 区域1   |  +--------+ +--------+ +--------+       |
| 区域2   |  | 温度 42 | | 压力 5.2| | 流量 300|       |
| 区域3   |  +--------+ +--------+ +--------+       |
|        |  +-----------------------------------+  |
|        |  | 趋势曲线图 (Canvas)               |  |
|        |  +-----------------------------------+  |
+--------+-----------------------------------------+
| 告警栏 | 2条未处理 · 最新: [2026-05-27 09:30] 温度过高 |
+--------------------------------------------------+
```

**关键 QML 组件**：
- `Pane` / `Frame` 作为容器
- `TableView` + 自定义 delegate 展示数据表
- `Canvas` 绘制趋势曲线
- `ListView` + `Timer` 刷新告警列表
- `SwipeView` 多屏切换

### 仪表盘/概览屏

- 左中右三栏布局
- 顶部 KPI 卡片（Label + 大字号数值 + 单位）
- 中部图表区（饼图/柱形图用 Canvas 或第三方 Qt 图表）
- 底部事件流（滚动 ListView）

### 告警/事件详情屏

- 全屏布局
- 顶部为告警标题（红色背景）
- 中部为关联标签值表（TableView）
- 底部为操作按钮（确认/静音/跳转设备）

## 颜色系统

### 工业语义色

| 色名 | 色值 | 用途 |
|------|------|------|
| alarm-red | #FF4444 | 紧急告警、危险状态、停机 |
| warning-orange | #FFA500 | 预警、边界值、需要关注 |
| normal-green | #4CAF50 | 正常、运行中、就绪 |
| info-blue | #2196F3 | 信息、链接、可交互 |
| disabled-gray | #9E9E9E | 禁用、离线、不可用 |
| background-dark | #1A1A2E | 深色主题背景 |
| background-light | #F5F5F5 | 浅色主题背景 |
| text-primary | #212121 | 主要文字 |
| text-secondary | #757575 | 次要文字/标签 |

### 状态指示器模式

```qml
// 状态指示灯 QML 模式
Rectangle {
    width: 12; height: 12; radius: 6
    color: status === "alarm"  ? "#FF4444"
         : status === "warning" ? "#FFA500"
         : status === "normal"  ? "#4CAF50"
         :                        "#9E9E9E"
    Behavior on color { ColorAnimation { duration: 200 } }
}
```

## 布局与排版

### 字号规范

| 用途 | Qt 字号 | PointSize | 场景 |
|------|---------|-----------|------|
| 标题 | `font.pointSize: 18` | 18pt | 页面/屏标题 |
| 卡片数值 | `font.pointSize: 24` | 24pt | KPI 大数值 |
| 正文 | `font.pointSize: 12` | 12pt | 列表、描述 |
| 标签 | `font.pointSize: 10` | 10pt | 字段名、单位 |
| 辅助 | `font.pointSize: 8` | 8pt | 时间戳、状态 |

### 间距规范

- 容器 padding: 16px
- 组件间隔: 8px
- 卡片内部间隔: 12px
- 分组标题与内容间隔: 4px

## UX 最佳实践（工业场景）

### 实时数据刷新

```qml
Timer {
    interval: 1000
    running: true
    repeat: true
    onTriggered: model.refresh()
}
```

- 仪表盘刷新率 ≤ 1s
- 趋势曲线刷新率 ≤ 500ms（用 Canvas 批量绘制）
- 告警列表即时推送（用信号/slot 而非轮询）
- 长时间无数据须显示 stale 状态（灰色 + "旧数据"标签）

### 告警处理流程

1. 告警到达 → 顶部闪烁（ColorAnimation + 红色背景）
2. 操作员确认 → 闪烁停止但保持红色
3. 状态恢复 → 变为绿色
4. 历史入库 → Move to history model

### 操作确认

- 破坏性操作（停机、复位、写值）必须弹出确认对话框
- `Dialog { standardButtons: Dialog.Ok | Dialog.Cancel }`
- 确认前显示当前值和目标值对比

### 响应式缩放

- 工业屏分辨率固定（1920x1080、1280x720 为主）
- 用 `Screen.width` + 比例因子实现布局自适应
- 避免 ScrollView 嵌套
- 临界值断点：<1024 单栏，1024-1600 双栏，>1600 三栏

### 暗色主题

工业 HMI 默认使用暗色主题：
- 背景 `#1A1A2E` — 降低操作员视觉疲劳
- 内容区 `#16213E` — 与背景有可辨区别
- 卡片 `#0F3460` — 突出内容区块
- 文字 `#E0E0E0` — 确保高对比度可读

## 反模式（避免）

| 反模式 | 说明 | 替代 |
|--------|------|------|
| 过多颜色 | 一屏超过 5 种语义色 | 仅使用语义色表 8 色 |
| 按钮过小 | touch target < 44px | 至少 48px height |
| 无意义的动画 | 持续闪烁/旋转 | 仅用于状态变化瞬间 |
| 纯文本告警 | 无颜色/图标辅助 | 颜色 + 图标 + 文字 |
| 浮动面板 | 非模态覆盖 | 使用 Drawer / Dialog |
| 字体不一致 | 多种字重/字族混用 | 统一 Noto Sans SC |

## 示例：告警面板 QML 骨架

```qml
Pane {
    ColumnLayout {
        RowLayout {
            Label { text: "实时告警"; font.pointSize: 18 }
            Label { text: model.unacknowledgedCount + " 条未处理"
                    color: "#FF4444"; font.pointSize: 12 }
        }
        ListView {
            Layout.fillWidth: true; Layout.fillHeight: true
            model: alarmModel
            delegate: Rectangle {
                width: ListView.view.width; height: 48
                color: model.severity === "critical" ? "#33FF4444" : "transparent"
                RowLayout {
                    Rectangle { width: 8; height: 8; radius: 4
                        color: model.severity === "critical" ? "#FF4444" : "#FFA500" }
                    Label { text: model.timestamp }
                    Label { text: model.message; Layout.fillWidth: true }
                }
            }
        }
    }
}
```
