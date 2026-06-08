> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-06
> Pair: docs/04-development/user-manual/runtime-quickstart_EN.md
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation

# Huayan Runtime 快速入门

## 前置要求

- 已按照项目快速入门指南完成源码构建
- 可执行文件位于 `./build/bin/SCADARuntime`
- 存在一个 `.hy` 项目文件（例如 `examples/runtime-minimal/minimal-demo.hy`）

## 启动 Runtime

```bash
./build/bin/SCADARuntime --project examples/runtime-minimal/minimal-demo.hy
```

Runtime 启动后，主窗口打开并加载指定项目。如果没有 `--project` 参数，Runtime 启动空窗口。启动日志写入 `/tmp/huayan-runtime-startup.log`，用于排查启动问题。

## 主界面布局

Runtime 主界面由以下区域组成：

- **顶部导航栏**: 显示项目名称、当前页面标题、连接状态指示灯
- **主内容区**: 根据当前页面渲染对应的工业仪表盘组件
- **状态栏**: 显示 MQTT broker 连接状态、数据质量指示、系统时间

## 页面导航

项目可包含多个页面。导航方式取决于项目配置：

- **侧边导航**: 如果项目配置了侧边栏，点击页面名称切换
- **页面链接**: 配置的动作可将按钮点击关联到页面跳转
- **默认页面**: 项目第一个页面作为启动时显示的默认页面

## 组件交互

Runtime 支持以下工业显示组件：

- **HyGauge（仪表盘）**: 模拟指针表盘，显示数值、单位和质量戳。支持配置告警上下限，超限时指针变为红色
- **HyTrend（趋势图）**: 迷你趋势折线图，显示最近 N 个数据点的变化趋势。鼠标悬停可查看具体数值
- **HyButton（控制按钮）**: 工业控制按钮，支持点动（momentary）和自锁（toggle）两种模式
- **DiagnosticPanel（诊断面板）**: 侧边栏显示设备连接健康状态，包括 MQTT、Modbus、OPC UA 各数据源的实时状态

## Tag 监控

Runtime 通过 MQTT 订阅实时 tag 数据。数据路径格式为 `huayan/v1/tags/{area}/{device}/{tag}`。每个 tag 包含三个属性：

- **value**: 当前数值（double 类型）
- **quality**: 质量戳（0=正常, 1=异常, 2=不确定）
- **timestamp**: 数据更新时间戳

在 Mock 模式下（默认启动），Runtime 内部生成 14 个模拟 tag 数据，覆盖气体监测、通风、排水等工业场景。

## 数据可视化

Dashboard 页面将 tag 值以卡片形式组织展示。每个卡片显示 tag 名称、当前值、单位和状态色块。绿色表示数据正常，黄色表示数据陈旧，红色表示数据异常或连接断开。

## 报警查看与确认

报警触发时，界面顶部弹出浮动通知栏（AlarmNotificationBar），显示报警摘要和严重级别。

- **报警列表面板**（AlarmListPanel）: 列出所有活跃报警，每条记录包含 tag 名称、报警类型、触发值、阈值、严重级别、触发时间
- **确认操作**: 在报警列表中点击"确认"按钮，提交 acknowledge 操作。点击"全部确认"可批量处理
- **报警清除**: 当 tag 值恢复到正常范围后，报警状态可被清除

## 趋势图查看

完整的趋势面板（HyTrendPanel）用于查看历史趋势：

- 预置时间范围按钮：1 小时、6 小时、24 小时
- 自定义时间段：手动输入起始和结束时间
- 多 tag 对比：叠加显示多条曲线，点击图例切换可见性
- 交互操作：拖拽平移时间轴，滚动滚轮缩放
- 自动刷新：可配置自动刷新间隔

趋势数据由历史数据服务（port 8086）提供 REST API。

## 连接状态指示

状态栏显示当前 MQTT broker 的连接状态：

- **已连接**: 绿色指示灯，显示 broker 地址
- **正在连接**: 黄色闪烁指示灯
- **已断开**: 红色指示灯
- **Mock 模式**: 蓝色指示灯，标注 "Mock"

通过 `MqttDataBridge` 的 `connectToBroker()` 和 `disconnectFromBroker()` 方法可在运行时切换连接。

## 常见问题

| 现象 | 可能原因 |
|------|----------|
| Runtime 启动后立即退出 | 项目文件未找到或解析错误，检查 `--project` 路径 |
| 卡片显示空白值 | TagService 或绑定初始化失败，检查终端输出 |
| 连接状态一直显示"已断开" | MQTT broker 未运行或地址错误，默认连接 `tcp://localhost:1883` |
| 趋势图无数据 | 历史数据服务未启动或不可达，确认服务运行在 port 8086 |
