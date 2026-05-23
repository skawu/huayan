# Scene Runtime Architecture

## 长期方向

Huayan 长期方向：

```text
SceneGraph
+
RuntimeGraph
+
DataFlow
+
EventFlow
+
AlarmState
+
Industrial Assets
```

## SceneGraph

SceneGraph 负责：

- 工业场景结构
- 空间布局
- 场景层级
- 工业资产层
- Overlay 层

## RuntimeGraph

RuntimeGraph 负责：

- 数据流
- 事件流
- 状态流
- 告警流
- 协议适配

## Scene Runtime

Scene Runtime：

```text
工业场景
=
运行模型的一部分
```

不允许：

- 纯静态背景
- 单纯 UI 页面
- 控件堆叠式场景

## Overlay 层

必须支持：

- Alarm Overlay
- Data Overlay
- Video Overlay
- Runtime Overlay
- Selection Overlay

## 长期目标

Huayan Runtime 最终目标：

```text
模型驱动工业场景系统
```
