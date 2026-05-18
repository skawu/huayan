# Huayan 项目定位

> Status: canonical  
> Sources: `README.md`, `docs/project-brain/vision.md`, `docs/project-brain/current-state.md`

Huayan 是基于 Qt 6.8.3 / QML 的模型驱动工业应用平台。

SCADA/HMI 是 Huayan 在工业应用中的运行展示、监控交互和工程交付形态之一，不是项目上位定义。

Huayan 当前可以从工业可视化、运行监控和工程交付切入，但长期目标是围绕 ProjectDocument、DataFlow、EventFlow、ProtocolAdapter、AlarmState、TrendService、RuntimeGraph、ServiceGraph、ProjectGraph、行业应用包和 Runtime Node 形成模型驱动分布式工业应用平台。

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
- 传统 SCADA/HMI 替代品
- Web 后台项目
- 控件堆叠式 QML Demo

## 当前阶段

当前阶段的重点不是继续扩大战略概念，而是围绕 DataFlow、EventFlow、ProtocolAdapter、AlarmState、TrendService 和 RuntimeGraph 打穿模型驱动最小闭环。

同时，所有任务领取必须执行 Atomic Task Gate：非原子任务必须先拆分，不得直接开发。