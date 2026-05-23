# Huayan Industrial Visual Strategy

## 1. 核心目标

Huayan 不允许退化为：

- 深色主题后台系统
- 工业风管理 UI
- 控件堆叠式 SCADA
- 技术 Demo 风格 Runtime

Huayan 必须建立：

```text
Industrial Credibility
=
Industrial Assets
+
State Expression
+
SceneGraph
+
Runtime Expression
```

工业可信度是长期核心产品目标之一。

## 2. 三层视觉体系

### 第一层：Industrial Design System

基础设计系统：

- Button
- Panel
- Card
- Table
- Trend
- AlarmBar
- StatusTag
- Dialog

目标：

- 一致性
- 深色主题
- Runtime 状态表达
- 工业 UI 基础能力

### 第二层：Industrial Components

工业组件层：

- Pump
- Valve
- Motor
- Belt
- Camera
- Sensor
- PowerCabinet

工业组件不是静态图片。

必须：

```text
SVG Asset
+
QML State Layer
+
DataFlow
+
AlarmState
```

### 第三层：Industrial Scene

工业场景层：

- 综采工作面
- 综掘工作面
- 皮带运输
- 泵站
- 配电系统
- 视频监控墙

场景页必须：

```text
Industrial Main Visual
+
Data Overlay
+
Alarm Overlay
+
Video Overlay
+
Runtime Status
```

不允许只由普通控件堆叠组成。

## 3. Asset 与 State 分离

必须坚持：

```text
Asset != State
```

### Asset Layer

负责：

- 设备外观
- 工业质感
- 工艺结构
- 空间层次

推荐：

- SVG
- 分层 SVG
- 深色主题适配

### State Layer

负责：

- 运行
- 停止
- 告警
- 离线
- 数据过期
- 高亮
- hover
- 选中

推荐：

- QML Overlay
- Glow
- Animation
- AlarmState

### Model Layer

负责：

- DataFlow
- EventFlow
- RuntimeGraph
- AlarmState
- ProtocolAdapter

## 4. SceneGraph 方向

长期方向：

```text
SceneGraph
+
RuntimeGraph
+
Industrial Assets
+
DataFlow
+
AlarmState
```

工业场景必须成为运行模型的一部分。

## 5. 煤矿方向

煤矿是当前优先行业。

原因：

- 高工业视觉壁垒
- 高运行态复杂度
- 视频融合价值高
- 综采设备天然具备工业可信感
- 调度 Runtime 价值高

优先场景：

- 综采工作面
- 皮带运输系统
- 泵站系统
- 配电系统
- 视频融合调度

## 6. Merge Gate 要求

后续 Merge Gate 必须检查：

- 是否退化为后台系统
- 是否缺少工业主视觉
- 是否只有控件堆叠
- 是否缺少状态表达
- 是否破坏 Industrial Design Language

## 7. AI Executor Rules

AI 不允许：

- 使用普通后台 UI 替代工业运行界面
- 使用简单几何图形承载全部工业视觉
- 忽略工业场景表达

AI 必须优先：

- Industrial Credibility
- Scene Runtime
- State Expression
- Industrial Main Visual
