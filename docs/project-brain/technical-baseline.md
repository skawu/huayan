# Huayan Project Brain：技术基线

## 1. 固定技术路线

Huayan 当前固定技术路线：

- Qt：**Qt 6.8.3**
- UI：QML
- 构建：CMake
- 语言：C++ / QML
- 设计风格：Qt 原生风格 + Huayan Industrial Design System
- 运行理念：本地优先、跨平台、模块化、模型驱动

## 2. 不允许偏离

项目当前不做 Web 重构，不迁移到 Electron、Web 前端框架或纯浏览器架构。

禁止方向：

- 不以 React/Vue/Web 作为主 Runtime 技术栈。
- 不把 Designer 改成 Web 应用。
- 不把 Runtime 改成浏览器壳。
- 不为了短期展示绕过 Qt/QML 架构。
- 不引入与 Qt 6.8.3 路线冲突的大型 UI 技术栈。

可接受方向：

- 后续可研究 Web 访问或远程查看，但必须作为扩展能力，不替代 Qt 主线。
- 可研究模型导出、远程部署、边缘协同，但 Runtime 主线仍坚持 Qt/QML。

## 3. 核心模块边界

```text
Designer
  → 编辑工程模型
  → 编辑 DataFlow / EventFlow / 组件属性 / 工程资源

ProjectDocument
  → 承载 .hy 工程模型
  → 统一保存 pages / components / tags / bindingModels / actionModels / dataSources / alarms

Runtime
  → 加载 .hy 工程
  → 构建 RuntimeGraph
  → 驱动 QML 页面和组件

RuntimeDataBridge
  → 提供统一数据访问层
  → 接收静态数据、模拟数据、ProtocolAdapter 输出
  → 服务 DataFlow / AlarmState / TrendService

Shared QML Components
  → Designer 和 Runtime 共用组件体系
  → 不直接耦合协议
```

## 4. 模型驱动核心对象

| 对象 | 定义 | V1.1.0.0 目标 |
|---|---|---|
| DataFlow | 数据源节点到组件属性的数据流 | Binding UI 最小闭环 |
| EventFlow | 触发事件到 Runtime 分发和反馈的事件链 | Action UI / ActionExecutor 最小闭环 |
| ProtocolAdapter | 外部协议进入 RuntimeDataBridge 的数据源节点 | Modbus TCP / MQTT 最小闭环 |
| AlarmState | 规则驱动的告警状态机 | AlarmService 最小闭环 |
| TrendService | 对 DataFlow/TagValue 采样形成时间序列 | 趋势最小闭环 |
| RuntimeGraph | Runtime 加载工程后的运行模型图 | V1.2.0.0 增强 |
| ServiceGraph | Runtime 服务节点依赖关系图 | V1.2.0.0 增强 |

## 5. GUI 验收技术基线

CI 不能替代所有 GUI 验收。

涉及以下内容时必须宿主机验收：

- Designer 真实窗口启动。
- Runtime 无参数启动。
- Runtime `--project` 启动。
- install/package 解压后运行。
- QML import、Qt DLL、platform plugin、resources 路径。
- 视觉启动截图或录屏。

## 6. 发布包基线

Windows 发布包必须关注：

- Qt DLL 完整性。
- QML module 完整性。
- platform plugins。
- qt.conf。
- examples/projects。
- docs。
- resources / shared qml。
- Runtime 和 Designer 可视化启动。
