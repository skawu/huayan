# Huayan 项目定位

> Status: canonical  
> Sources: `README.md`, `docs/01-product/business-architecture.md`, `docs/03-architecture/technical-architecture.md`

Huayan 是面向工业现场与工程交付的模型驱动工业应用平台，基于 Qt 6.8.3 / QML / C++ / CMake 技术栈。

## 固定技术路线

Huayan 必须坚持：

- Qt 6.8.3
- QML
- CMake
- C++
- Runtime First
- 模型驱动
- Industrial Design System
- 工业可信度
- GitHub 是事实源
- merged-main 才算完成

## 不可简化为

不得把 Huayan 简化为：

- 页面项目
- 监控面板项目
- Web 后台项目
- 控件堆叠式 QML Demo

## 当前阶段

V1.1.0.0 阶段的重点不是继续扩大战略概念，而是围绕 DataFlow、EventFlow、ProtocolAdapter、AlarmState、TrendService 和 RuntimeGraph 打穿模型驱动最小闭环。
