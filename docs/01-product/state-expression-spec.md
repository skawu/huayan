# StateExpression 状态表达规范

> 版本：v0.1 | 最后更新：2026-05-29 | 状态：草稿
> 本规范定义 Huayan 平台统一的状态表达系统，所有 IDS 组件和 Industrial Components 的状态视觉表达必须遵循本标准。

---

## 1. 核心原则

### 1.1 Asset ≠ State
**SVG/Canvas 资产与 QML 状态层严格分离。** 组件的设备图形（如泵体外壳、电机轮廓）与状态表达（运行/告警/离线等）是两层独立的系统。

`
┌─────────────────────────────────────┐
│  资产层（Asset Layer）              │
│  - 设备 SVG/Canvas 渲染             │
│  - 固定的设备轮廓与形状              │
│  - 不随状态变化                      │
├─────────────────────────────────────┤
│  状态层（State Layer）               │
│  - 颜色覆盖/闪烁动画/标签叠加         │
│  - 随状态切换自动变化                │
│  - 透明覆盖在资产层之上              │
└─────────────────────────────────────┘
`

### 1.2 状态一致性
所有组件（IDS + Industrial Components）的状态表达必须使用统一的状态颜色、动画、优先级规则。

### 1.3 克制原则
- 状态表达必须清晰可辨，但不喧宾夺主
- 正常状态下状态层透明/接近透明
- 仅告警和异常状态使用高视觉权重表达

---

## 2. 基础状态定义

### 2.1 五种基础状态

| 状态 | 标识符 | 优先级 | 含义 |
|------|--------|--------|------|
| 运行中 | Running | 4 | 设备正常运行，数据实时更新 |
| 已停止 | Stopped | 5 | 设备停止运行，数据为最后值 |
| 告警中 | Alarm | 1（最高） | 设备异常，需操作人员关注 |
| 离线 | Offline | 2 | 通信中断，无法获取数据 |
| 数据过期 | DataExpired | 3 | 数据超过刷新周期未更新 |

### 2.2 状态优先级
当多个状态同时适用时（如告警中且数据过期），按优先级取最高者：

`
Alarm (1) > Offline (2) > DataExpired (3) > Running (4) > Stopped (5)
`

### 2.3 状态转换规则
`
初始化 → Stopped → Running ↔ Alarm
                 ↘ Offline → Running (重连后)
Running → DataExpired → Offline (超时 → 断连)
Running → Stopped (正常停机)
Alarm → Running (告警恢复)
`

---

## 3. 状态颜色规范

### 3.1 标准色板

| 状态 | 主色 | 色值 | 背景色 | 文字色 | 色相助记 |
|------|------|------|--------|--------|----------|
| Running | 绿 | #4CAF50 | #E8F5E9 | #1B5E20 | 运行=绿灯 |
| Stopped | 灰 | #9E9E9E | #F5F5F5 | #616161 | 停止=灰色 |
| Alarm | 红 | #F44336 | #FFEBEE | #B71C1C | 告警=红灯 |
| Offline | 黄 | #FFC107 | #FFF8E1 | #F57F17 | 离线=黄色 |
| DataExpired | 橙 | #FF9800 | #FFF3E0 | #E65100 | 过期=橙色 |

### 3.2 颜色使用规则

各状态的颜色应用在不同组件元素上：

| 元素 | Running | Stopped | Alarm | Offline | DataExpired |
|------|---------|---------|-------|---------|-------------|
| 状态圆点 | #4CAF50 | #9E9E9E | #F44336 | #FFC107 | #FF9800 |
| 状态边框 | #4CAF50 | #9E9E9E | #F44336闪烁 | #FFC107 | #FF9800 |
| 数值文字 | #1B5E20 默认 | #616161 灰 | #B71C1C 红 | #F57F17 黄 | #E65100 橙 |
| 背景覆盖 | 无 | 无 | #FFEBEE | #FFF8E1 | #FFF3E0 |
| 标签背景 | 无 | 无 | #F44336 | #FFC107 | #FF9800 |
| 闪烁效果 | 无 | 无 | 500ms 交替 | 无 | 1s 交替 |

---

## 4. 过渡动画规范

### 4.1 状态切换动画

`qml
// 通用状态切换动画配置
property var stateTransitions: {
    "default": { duration: 300, easing: Easing.InOutQuad },
    "alarm": { duration: 200, easing: Easing.OutQuad },
    "recovery": { duration: 500, easing: Easing.InOutSine }
}
`

| 切换类型 | 动画类型 | 时长 | 缓动函数 |
|---------|---------|------|---------|
| Running ↔ Stopped | 颜色淡入淡出 | 300ms | InOutQuad |
| → Alarm | 颜色突变 + 闪烁启动 | 200ms | OutQuad |
| Alarm → 其他 | 闪烁停止 + 颜色渐变 | 500ms | InOutSine |
| → Offline | 半透明渐变 | 400ms | InQuad |
| Offline → Running | 透明度恢复 | 300ms | OutQuad |
| → DataExpired | 数值变灰 + 缓慢呼吸 | 1000ms | InOutSine |

### 4.2 告警闪烁动画

`
告警触发时：
  ┌──────┐      ┌──────┐      ┌──────┐
  │ 红色  │      │透明  │      │ 红色  │
  │      │ ──→  │      │ ──→  │      │
  └──────┘      └──────┘      └──────┘
  0ms          250ms          500ms
  （周期 500ms，持续闪烁直到确认或恢复）
  
确认告警后（isAcknowledged = true）：
  闪烁停止 → 保留红色但不闪烁

告警恢复后：
  闪烁停止 → 颜色渐变回到 Running 绿色（500ms）
`

### 4.3 数据过期呼吸动画

`
数据过期时：
  ┌────┐     ┌────┐     ┌────┐
  │橙色 │     │淡橙 │     │橙色 │
  │    │ ──→ │    │ ──→ │    │
  └────┘     └────┘     └────┘
  0ms       500ms       1000ms
  （周期 1000ms，缓慢呼吸）
`

---

## 5. QML 实现规范

### 5.1 HyStateColors
QtObject 单例，定义 5 种状态的标准色值。

`qml
// HyStateColors.qml 接口设计
pragma Singleton
QtObject {
    // 主色
    readonly property color runningColor: "#4CAF50"
    readonly property color stoppedColor: "#9E9E9E"
    readonly property color alarmColor: "#F44336"
    readonly property color offlineColor: "#FFC107"
    readonly property color dataExpiredColor: "#FF9800"

    // 背景色
    readonly property color runningBackground: "#E8F5E9"
    readonly property color stoppedBackground: "#F5F5F5"
    readonly property color alarmBackground: "#FFEBEE"
    readonly property color offlineBackground: "#FFF8E1"
    readonly property color dataExpiredBackground: "#FFF3E0"

    // 文字色
    readonly property color runningText: "#1B5E20"
    readonly property color stoppedText: "#616161"
    readonly property color alarmText: "#B71C1C"
    readonly property color offlineText: "#F57F17"
    readonly property color dataExpiredText: "#E65100"

    // 获取状态色的函数
    function color(state) { /* 根据 HyState 枚举返回对应主色 */ }
    function backgroundColor(state) { /* 返回对应背景色 */ }
    function textColor(state) { /* 返回对应文字色 */ }
}
`

### 5.2 HyStateAnimations
QtObject 单例，提供预定义的状态切换动画。

`qml
// HyStateAnimations.qml 接口设计
pragma Singleton
QtObject {
    function createColorTransition(target, fromColor, toColor, duration) { /* 返回 ColorAnimation */ }
    function createFlashAnimation(target, flashColor, interval) { /* 返回 SequentialAnimation */ }
    function createBreathAnimation(target, breathColor, interval) { /* 返回 SequentialAnimation */ }
}
`

### 5.3 HyStateLayer
可附着到任意 Item 的状态叠加层。

`qml
// HyStateLayer.qml 接口设计
Item {
    property int currentState: HyState.Running  // 当前状态
    property bool isFlashing: false              // 是否闪烁（Alarm 时自动 true）
    property bool isAcknowledged: false          // 是否已确认（Alarm 时停止闪烁）
    property real flashInterval: 500             // 闪烁间隔 ms
}
`

---

## 6. 组件状态覆盖矩阵

| 组件 | Running | Stopped | Alarm | Offline | DataExpired |
|------|---------|---------|-------|---------|-------------|
| HyButton | 正常操作 | 灰色禁用 | 红色危险 | 禁用+图标 | 禁用 |
| HyPanel | 绿边框 | 灰边框 | 红闪边框 | 黄边框 | 橙边框 |
| HyCard | 正常显示 | 灰值 | 值标红 | "--" 显示 | 值渐隐 |
| HyTable | 绿条纹 | 灰条纹 | 红行 | 黄行 | 橙行 |
| HyTrend | 正常曲线 | 灰曲线 | 红色阈值超限 | 无数据占位 | 曲线渐隐 |
| HyAlarmBar | 无告警 | — | 红闪条目 | 黄框 | — |
| HyMetricCard | 正常 | 灰色 | 红背景+闪烁 | 黄背景 | 橙呼吸 |
| HySummaryStrip | 绿点 | 灰点 | 红点+闪 | 黄点 | 橙点 |
| HyPump | 旋转+绿 | 静止+灰 | 红闪+停转 | 灰半透明 | 橙呼吸 |
| HyValve | 调节+绿 | 固定+灰 | 偏差红闪 | 灰半透明 | 橙呼吸 |
| HyMotor | 旋转+绿 | 静止+灰 | 超限红闪 | 灰半透明 | 橙呼吸 |
| HyBelt | 运行+绿 | 静止+灰 | 故障红闪 | 灰半透明 | 橙呼吸 |
| HyCamera | 画面正常 | 无信号 | 视频丢失 | 灰半透明 | — |
| HyPipeAnimation | 流动+绿 | 静止+灰 | 泄漏红闪 | 灰 | — |
| HyTank | 液位+绿 | 静止+灰 | 超限红闪 | 灰 | 橙呼吸 |
| HyGauge | 指针+绿 | 归零+灰 | 超阈值红 | 灰 | 橙 |

---

## 7. 组件状态引用方式

所有组件统一通过 HyStateColors 单例获取状态色值：

`qml
import "../StateExpression"

Rectangle {
    color: HyStateColors.backgroundColor(currentState)
    Text {
        color: HyStateColors.textColor(currentState)
        text: value.toFixed(1)
    }
    // 状态边框
    Rectangle {
        border.color: HyStateColors.color(currentState)
    }
}
`

在实现阶段，每个组件通过 import StateExpression 1.0 或相对路径引用 ../StateExpression/HyStateColors.qml 获取状态颜色定义。
