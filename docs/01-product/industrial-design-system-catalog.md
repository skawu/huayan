# Industrial Design System 组件目录规范

> 版本：v0.1 | 最后更新：2026-05-29 | 状态：草稿
> 本规范定义 Huayan 平台工业设计系统（IDS）的 QML 组件目录，对应三层场景框架之平台能力层的"Runtime 人机交互界面"。

---

## 1. 设计原则

### 1.1 核心原则
- **工业风格优先**：功能至上，装饰节制。禁止科技风/大数据风/大屏风/SaaS风
- **状态驱动**：每个组件必须覆盖运行/停止/告警/离线/数据过期五种状态
- **Asset ≠ State**：SVG/Canvas 图形资产与 QML 状态层严格分离
- **一致性**：所有组件遵循统一的 Props 接口、信号命名、状态枚举规范

### 1.2 设计约束
- 颜色：低饱和度工业色系，背景深灰（#2D2D2D）或浅灰（#F0F0F0）
- 字体：等宽字体用于数据展示，无衬线字体用于标签
- 交互：鼠标 hover 反馈、点击选中、右键菜单（工业操作）
- 动画：克制使用，仅用于状态切换反馈和运行指示

---

## 2. QML 接口规范

### 2.1 属性命名规范
- 公共属性使用 camelCase
- 布尔属性用 is/has 前缀：isRunning, hasAlarm
- 颜色属性用 color 后缀：statusColor, ackgroundColor
- 数据属性使用名词：alue, unit, label, 	imestamp
- 内部属性使用 hy 前缀：hyInternalState, hyAnimationRunning

### 2.2 信号命名规范
- 用户操作信号用过去式：clicked(), 	oggled(), selected(index)
- 状态变化信号用 changed 后缀：stateChanged(newState), alueChanged(newValue)
- 告警信号：larmTriggered(level, message), larmCleared()

### 2.3 状态枚举规范
`qml
enum HyState {
    Running,      // 运行中 - 绿色
    Stopped,      // 已停止 - 灰色
    Alarm,        // 告警中 - 红色（高优先级闪烁）
    Offline,      // 离线 - 黄色
    DataExpired   // 数据过期 - 橙色
}
`

### 2.4 颜色系统
| 状态 | 色值 | 用途 | 优先级 |
|------|------|------|--------|
| Running | #4CAF50 / 绿色 | 设备运行、数据正常 | 4 |
| Stopped | #9E9E9E / 灰色 | 设备停止、无数据 | 5 |
| Alarm | #F44336 / 红色 | 告警触发、危险状态 | 1（最高） |
| Offline | #FFC107 / 黄色 | 通信中断、设备离线 | 2 |
| DataExpired | #FF9800 / 橙色 | 数据超时未更新 | 3 |

---

## 3. 组件目录

### 3.1 HyButton — 工业按钮

**文件**：HyButton.qml
**描述**：工业风格按钮组件，支持正常/hover/按下/禁用/加载中五种交互状态。用于工业操作面板中的启停控制、模式切换、确认操作等场景。

**Props 接口**：
| 属性 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| text | string | "Button" | 按钮标签文字 |
| iconSource | url | "" | 可选图标路径 |
| isEnabled | bool | true | 启用状态 |
| isLoading | bool | false | 加载中状态（显示旋转指示器） |
| buttonStyle | enum | Primary | Primary/Danger/Warning/Default |
| width | int | 120 | 按钮宽度 |
| height | int | 40 | 按钮高度 |

**状态覆盖**：running（正常运行）/ stopped（禁用灰化）/ alarm（危险操作红色警示）/ offline（通信中断不可操作）/ data-expired（数据过期时禁用）

**使用示例**：
`qml
HyButton {
    text: "启动皮带"
    buttonStyle: HyButton.Primary
    onClicked: { console.log("启动指令已发送") }
}
`

### 3.2 HyPanel — 面板容器

**文件**：HyPanel.qml
**描述**：工业面板容器组件，提供标题栏+内容区+状态边框的可折叠面板。用于将相关监控组件分组到逻辑区域。

**Props 接口**：
| 属性 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| title | string | "Panel" | 面板标题 |
| isCollapsible | bool | true | 是否可折叠 |
| isCollapsed | bool | false | 折叠状态 |
| statusState | int | Running | 面板状态（影响边框颜色） |
| headerColor | color | #37474F | 标题栏背景色 |
| contentWidth | int | parent.width | 内容区宽度 |
| contentHeight | int | 300 | 内容区高度 |

**状态覆盖**：面板边框颜色随状态变化：运行=绿色边框，告警=红色闪烁边框，离线=黄色边框

**使用示例**：
`qml
HyPanel {
    title: "主运输系统"
    statusState: HyState.Running
    // 子组件放在内容区
    HyButton { text: "紧急停机" }
}
`

### 3.3 HyCard — 数据卡片

**文件**：HyCard.qml
**描述**：数据展示卡片组件，用于在监控画面中展示关键设备或测点的综合数据。包含标题、主数值、单位、趋势小图和状态条。

**Props 接口**：
| 属性 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| title | string | "Card" | 卡片标题 |
| value | real | 0.0 | 主数值 |
| unit | string | "" | 数值单位 |
| decimalPlaces | int | 1 | 小数位数 |
| trendData | var | [] | 趋势数据数组 |
| statusState | int | Running | 卡片状态 |
| showTrend | bool | true | 是否显示趋势小图 |
| thresholdHigh | real | 100.0 | 高位告警阈值 |
| thresholdLow | real | 0.0 | 低位告警阈值 |

**状态覆盖**：数值超阈值自动触发告警状态；数据过期时数值显示"---"

**使用示例**：
`qml
HyCard {
    title: "皮带速度"
    value: 3.5
    unit: "m/s"
    statusState: HybridState.Alarm
    trendData: [3.2, 3.4, 3.5, 3.3, 3.6, 3.5]
}
`

### 3.4 HyTable — 工业数据表

**文件**：HyTable.qml
**描述**：工业级数据表格组件，用于展示测点列表、告警事件、操作日志等结构化数据。支持行条纹、状态色列、列冻结、虚拟滚动、排序功能。

**Props 接口**：
| 属性 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| columns | var | [] | 列定义数组 [{name, label, width, frozen}] |
| dataRows | var | [] | 数据行数组 |
| sortColumn | int | -1 | 排序列索引（-1=不排序） |
| sortAscending | bool | true | 排序方向 |
| frozenColumns | int | 0 | 冻结列数 |
| rowHeight | int | 32 | 行高 |
| showStatusColumn | bool | false | 是否显示状态色列 |

**状态覆盖**：状态色列根据每行的数据状态显示对应颜色

**使用示例**：
`qml
HyTable {
    columns: [{"name":"tag","label":"测点","width":120,"frozen":true}, {"name":"value","label":"数值","width":80}, {"name":"status","label":"状态","width":60}]
    dataRows: [{"tag":"皮带速度","value":3.5,"status":"正常"}, {"tag":"电机电流","value":85.2,"status":"告警"}]
    showStatusColumn: true
}
`

### 3.5 HyTrend — 时序趋势图

**文件**：HyTrend.qml
**描述**：时序趋势图组件，用于展示历史数据变化趋势。支持线图、柱图、区间填充、游标查看、时间范围选择、历史回放功能。

**Props 接口**：
| 属性 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| chartType | enum | Line | Line/Bar/Area |
| dataSeries | var | [] | 数据序列 [{timestamp, value}] |
| timeRange | int | 3600 | 时间范围（秒） |
| showCursor | bool | true | 是否显示游标 |
| yAxisMin | real | 0.0 | Y轴最小值 |
| yAxisMax | real | 100.0 | Y轴最大值 |
| thresholdLines | var | [] | 阈值线 [{value, color, label}] |
| title | string | "" | 图表标题 |

**状态覆盖**：数据过期时显示"数据加载中"占位；告警阈值线超限时红色高亮

**使用示例**：
`qml
HyTrend {
    title: "电机电流趋势"
    chartType: HyTrend.Line
    dataSeries: [{timestamp: "09:00", value: 82}, {timestamp: "09:05", value: 85}]
    thresholdLines: [{value: 90, color: "red", label: "告警值"}]
}
`

### 3.6 HyAlarmBar — 告警条

**文件**：HyAlarmBar.qml
**描述**：告警条组件，用于展示最新的告警事件。支持按告警级别显示颜色、闪烁动画、确认/静音/恢复操作。

**Props 接口**：
| 属性 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| alarms | var | [] | 告警列表 [{level, message, timestamp, isAcknowledged}] |
| maxVisible | int | 5 | 最大可见告警数 |
| isFlashing | bool | true | 新告警是否闪烁 |
| showTimeline | bool | false | 是否显示告警时间线 |
| alarmLevels | var | ["紧急","重要","一般"] | 告警级别定义 |

**状态覆盖**：紧急=红色闪烁，重要=橙色，一般=黄色；确认后停止闪烁

**使用示例**：
`qml
HyAlarmBar {
    alarms: [{"level":"紧急","message":"皮带撕裂检测触发","timestamp":"2026-05-29 10:30:00","isAcknowledged":false}]
    onAcknowledge: function(index) { console.log("确认告警:", index) }
}
`

### 3.7 HyMetricCard — 指标卡

**文件**：HyMetricCard.qml
**描述**：大号指标展示卡片，用于仪表盘或概览页面的关键绩效指标展示。包含大号数字、趋势箭头、与状态背景色。

**Props 接口**：
| 属性 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| label | string | "Metric" | 指标标签 |
| value | real | 0 | 指标数值 |
| unit | string | "" | 单位 |
| fontSize | int | 48 | 数字字体大小 |
| trend | enum | Up | Up/Down/Flat |
| trendColor | color | #4CAF50 | 趋势箭头颜色 |
| statusState | int | Running | 状态（影响背景色） |
| precision | int | 1 | 数字精度 |

**状态覆盖**：告警时背景变为浅红色；离线时显示"---"

**使用示例**：
`qml
HyMetricCard {
    label: "当前产量"
    value: 1250.5
    unit: "t"
    trend: HyMetricCard.Up
}
`

### 3.8 HySummaryStrip — 概览条

**文件**：HySummaryStrip.qml
**描述**：概览条组件，水平排列多个关键指标项，每个指标包含标签、数值、状态圆点。用于画面顶部或底部的快速概览区域。

**Props 接口**：
| 属性 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| metrics | var | [] | 指标数组 [{label, value, unit, state}] |
| itemWidth | int | 180 | 每个指标项宽度 |
| showLabels | bool | true | 是否显示标签 |
| spacing | int | 8 | 指标项间距 |
| backgroundColor | color | #37474F | 概览条背景色 |

**状态覆盖**：每个指标项的状态圆点显示对应状态颜色

**使用示例**：
`qml
HySummaryStrip {
    metrics: [
        {label: "皮带速度", value: "3.5", unit: "m/s", state: HyState.Running},
        {label: "电机电流", value: "85.2", unit: "A", state: HyState.Alarm},
        {label: "煤流量", value: "1200", unit: "t/h", state: HyState.Running}
    ]
}
`

---

## 4. 组件依赖关系

`
HyStateColors（基类）
├── HyStateIndicator（状态指示器，依赖 HyStateColors）
├── HyButton（按钮，依赖 HyStateColors）
├── HyPanel（面板容器，依赖 HyStateColors）
├── HyCard（数据卡片，依赖 HyStateIndicator）
├── HyTable（数据表，依赖 HyStateColors）
├── HyTrend（趋势图，无状态依赖）
├── HyAlarmBar（告警条，依赖 HyStateColors）
├── HyMetricCard（指标卡，依赖 HyStateColors）
└── HySummaryStrip（概览条，依赖 HyStateColors + HyStateIndicator）
`

> 所有组件在实现时需注册到 esources.qrc 文件中，确保 Qt 6.8 QML 引擎可加载。
> HyStateColors 和 HyStateIndicator 定义在 src/StateExpression/ 目录中，详见 StateExpression 规范。
