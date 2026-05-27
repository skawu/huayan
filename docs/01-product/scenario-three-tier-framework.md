# Huayan 三层场景框架

> Status: canonical-draft
> Maintainer: Project Owner
> Last updated: 2026-05-27
> 关联: #246 场景目录规划, #368 业务架构, product-definition, mining-industry-strategy, video-fusion-strategy

---

## 前置判断

本框架的定位判断：

```
Huayan = 模型驱动工业应用平台
         ↑
         不是 SCADA 工具，不是组态软件，不是 Web 平台
         SCADA 式 HMI 只是 Runtime 的人机交互界面的一种交付形态
```

Huayan 的业务主线：

```
行业场景 → 工程模型 → 数据/事件/动作组织 → Runtime 验证 → AI 辅助 → 交付资产 → 现场诊断 → 持续复用
```

这条主线上的每个环节都可能产生"场景"。本框架只覆盖**靠近行业场景那一端**的、与行业应用直接相关的场景分类。工程模型场景（如 Designer 编辑模型的动作场景）另有对应文档覆盖。

长期产品方向五个支柱：

```
工业 Runtime
+ 视频融合
+ 流媒体
+ VOIP
+ 调度系统
```

这五个支柱中，Runtime 的人机交互界面（即传统意义上的 SCADA/HMI 画面）采用了可配置模板思路来组织行业应用，但这只是 Runtime 职责的一部分，不是 Huayan 的顶层定义。

---

## 框架结构

三层体系用于组织 Huayan 的内置应用场景：

```
┌──────────────────────────────────────────────────────────────┐
│  部署层                                                       │
│  定义 Runtime 以什么形态、在什么硬件上运行                        │
│  单机桌面 / 边缘工控屏 / 分离部署 / 多机集群                      │
├──────────────────────────────────────────────────────────────┤
│  行业层                                                       │
│  定义完整的行业工业应用场景（工程模型 + 数据流 + 事件流 + Runtime） │
│  煤矿(P0) / 能源管理(P1) / 钢铁(P1) / 电力/油气/化工/... (P2)   │
├──────────────────────────────────────────────────────────────┤
│  平台能力层                                                    │
│  定义平台提供的基础能力和运行时服务                               │
│  Runtime 人机交互 / 视频融合 / 调度 / 流媒体 / VoIP              │
│  DataFlow / EventFlow / AlarmState / TrendService             │
│  ProtocolAdapter / AI 工程辅助                                 │
└──────────────────────────────────────────────────────────────┘
```

### 三层关系

- **行业层**里的每个场景是一个完整工业应用：包含自身领域的工程模型、数据流定义、事件流定义、Runtime 运行闭环。它通过**平台能力层**提供的能力来构建。
- **平台能力层**提供跨行业可复用的运行时服务（视频融合、调度、告警、趋势、协议适配等）。这些能力是平台自身的组成部分，不依赖行业。
- **部署层**定义 Runtime 的承载形态（桌面、边缘、分离、集群）。行业应用和平台能力必须在某个部署形态上运行。

### 什么是"一个场景"

一个"场景"在 Huayan 中的完整定义：

```
场景 =
  行业归属（煤矿/电力/能源/...）
  + 工程模型（pages / tags / bindings / actions / alarms / trends / dataSources）
  + 数据流（DataFlow：数据源→Binding→UI 属性）
  + 事件流（EventFlow：UI 信号→Action→写入/响应）
  + Runtime 表达（Industrial Scene：主视觉 + 数据Overlay + 告警Overlay + 视频Overlay）
  + 交付物（验证 checklist、tag 点表、部署说明）
```

不是一张"SCADA 画面"，而是一个可编辑、可运行、可交付、可复用的完整工业应用。

---

## 1. 行业层

### 1.1 总览

| 优先级 | 行业 | 子场景 | 当前状态 | 定位 |
|--------|------|--------|---------|------|
| **P0** | 煤矿 | 7个子场景 | 策略已定义、目录骨架已建、2个已有.hy原型 | 战略突破：高可视化价值、调度需求明确 |
| **P1** | 能源管理 | 1 | 骨架目录 | 横向扩展：碳排/能耗场景 |
| **P1** | 钢铁 | 2 | 骨架目录 | 横向扩展：产线、轧线 |
| **P2** | 电力(配电) | 1 | 骨架目录 | 保持骨架，不深度投入 |
| **P2** | 油气 | 1 | 骨架目录 | 保持骨架 |
| **P2** | 化工 | 1 | 骨架目录 | 保持骨架 |
| **P2** | 水务 | 1 | 骨架目录 | 保持骨架 |
| **P2** | 安防(视频) | 1 | 骨架目录 | 保持骨架 |
| **P2** | 交通 | 1 | 骨架目录 | 保持骨架 |

当前 `examples/projects/industry/` 实际有效目录：

```
coal-mining/     ← 7个子目录（综采、掘进、皮带、泵站、压风、供电、通风瓦斯）
power-grid/      ← 配电监控
energy-management/ ← 能源仪表板
oil-gas/         ← 管线监控
security/        ← 视频监控
factory/         ← 产线监控
```

### 1.2 P0: 煤矿

战略理由（引自 mining-industry-strategy.md）：

```
煤矿天然适合：
  Industrial Runtime
  + Video Fusion
  + Scene Runtime
```

煤矿具备：高工业视觉壁垒、高运行态复杂度、高调度复杂度、高视频融合价值、高工业可信度需求。

7个子场景：

| 编号 | 子场景 | 关键工业对象 | 视频融合价值 | 现有.hy基线 |
|------|--------|------------|------------|------------|
| CM-01 | 综采工作面 | 采煤机/支架/运输机/瓦斯 | ★★★★★ 视频辅助采煤 | 无 |
| CM-02 | 综掘工作面 | 掘进机/锚杆/皮带转载/除尘 | ★★★★ 远程遥控辅助 | 无 |
| CM-03 | 皮带运输 | 电机/滚筒/张力/跑偏/撕裂 | ★★★★★ 皮带状态视频复核 | conveyor-line-monitoring.hy |
| CM-04 | 排水泵站 | 水泵/阀门/管道/液位 | ★★ 基本 | pump-station-monitoring.hy |
| CM-05 | 压风机房 | 空压机/储气罐/冷却塔 | ★★ 基本 | air-compressor-station-monitoring.hy |
| CM-06 | 供电硐室 | 开关柜/变压器/绝缘监测 | ★★ 基本 | power-environment-monitoring.hy |
| CM-07 | 通风瓦斯 | 主通风机/风门/瓦斯传感器 | ★★★★ 瓦斯区域视频确认 | 无 |

**行业参照**（仅用于了解市场格局，非对标）：

| 厂商 | 覆盖范围 | 与Huayan差异 | 可借鉴 |
|------|---------|-------------|--------|
| 天玛智控(SAM/SAC) | 综采电液控+采煤机自动化 | 专用控制器+上位机，封闭生态 | 综采工艺流程知识 |
| 龙软科技 | 煤矿GIS/透明工作面/数字孪生 | 偏地测空间 | 三维场景表达思路 |
| 华宁 | 皮带集控/保护/语音 | 单一面板 | 皮带保护协议标准 |
| 山源科技 | 5G+融合通信调度 | 偏通信，弱工业可视化 | 通信调度接口 |
| 科达 | AI视频分析(皮带异物/人员违规) | 偏AI识别 | 端侧AI输出作为数据源 |

**结论**: 煤矿领域目前没有一个统一平台能做到"工业Runtime + 视频融合 + 调度"。天玛做控制不做可视化，龙软做空间不做实时，山源做调度不做SCADA。Huayan 以模型驱动工业应用平台的形式切入，将这些能力统一在同一个平台能力层中。

### 1.3 P1: 能源管理

| 子场景 | 工业对象 | 数据维度 |
|--------|---------|---------|
| EM-01 能源仪表板 | 电表/水表/气表/热表 | 用量/需量/峰谷/碳排/分项 |

**行业参照**: 西门子 Energy Manager Pro、施耐德 EcoStruxure Power、英威腾能源管理

**差异定位**: 能源管理在专业领域已有成熟商业方案。Huayan 不做能源管理平台，而是在工业应用场景中内置能量数据的采集与展示能力，作为工业应用的一个数据维度。

### 1.4 P1: 钢铁

| 子场景 | 工业对象 | 数据维度 |
|--------|---------|---------|
| FM-01 生产线监控 | 工位/机器人/传送带 | OEE/节拍/产量/停机 |
| SM-01 轧线监控 | 轧机/加热炉/卷取机 | 轧制力/温度/速度/厚度 |

**行业参照**: 宝信软件(宝武生态)、Rockwell FactoryTalk、西门子 SIMATIC IT

### 1.5 P2: 其他行业

不深度投入。保持目录骨架，通过煤矿验证的平台架构和组件体系，后续可横向扩展。

---

## 2. 平台能力层

### 2.1 全景

平台能力层是 Huayan 区别于"普通组态软件"和"纯SCADA工具"的核心——它是一个**工业应用平台**，提供跨行业的运行时能力和服务，而非画面编辑器。

```
平台能力层
├── Runtime 人机交互界面（SCADA/HMI 式交付是其中一种形态）
├── 视频融合（战略支柱 #2） 
├── 调度系统（战略支柱 #3）
├── 流媒体（战略支柱 #4）
├── VoIP（战略支柱 #5）
├── 工程模型体系（ProjectDocument / DataFlow / EventFlow / BindingModel / ActionModel）
├── 协议适配层（ProtocolAdapter：Modbus / MQTT / OPC UA）
├── AlarmState（告警状态机）
├── TrendService（时序数据服务）
├── AI 工程辅助（上下文管理 + 草案生成 + 诊断分析）
└── 部署与交付（工程校验 / 诊断 / 打包）
```

### 2.2 Runtime 人机交互界面

这是传统意义上"SCADA画面"对应的部分，但在 Huayan 中是**平台能力层的一个子集**，而非顶层定义。

```
Runtime 人机交互 =
  Industrial Design System（Button/Panel/Card/Table/Trend/AlarmBar/...）
  + Industrial Components（Pump/Valve/Motor/Belt/Camera/...）
  + Industrial Scene（综采/皮带/泵站/...）
  + State Expression（运行/停止/告警/离线/数据过期/高亮/hover/选中）
  + Asset ≠ State（SVG资产与QML状态层分离）
```

### 2.3 设计约束（强制）

```
Huayan 的设计语言 = Qt 风格的现代工业设计系统

关键词：工业感 · 深色优先 · 信息密度可控 · 状态清晰
       数据流可解释 · 事件链可追踪 · 告警状态机可理解
       适配触控和大屏

绝对不允许的风格：
  ❌ 科技风（蓝色光效 + 霓虹线条 + 炫光背景）
  ❌ 大数据风（大号数字 + 红橙渐变 + 全屏KPI卡片）
  ❌ 纯大屏风（只有调度数据无工业场景视觉）
  ❌ SaaS 风格 Runtime（后台管理系统感）
  ❌ 低信息密度 Runtime（大面积空白或纯装饰元素）
  ❌ 控件堆叠式 SCADA（面板+数值堆叠，无主视觉）
  ❌ 技术 Demo 风格（简单几何图形代表设备）

必须建立的公式：
  Industrial Credibility = 
    Industrial Assets（SVG设备图+分层资产）
    + State Expression（运行态表达+状态覆盖）
    + SceneGraph（工业场景作为运行模型的一部分）
    + Runtime Expression（运行状态实时呈现）
```

### 2.4 视频融合

视频融合不是"SCADA的一个插件"，而是与 Runtime 并列的战略支柱。

三个演进层级：

| 层级 | 能力 | 技术 |
|------|------|------|
| 基础 | 视频墙：多路 RTSP/GB28181 同时显示 | FFmpeg → QML VideoOutput |
| 中级 | 视频联动：告警→自动弹窗→预置位→数据叠加 | AlarmState + EventFlow + PTZ控制 |
| 高级 | 视频分析融合：AI识别结果作为传感器数据接入 | 端侧AI → TagService |

### 2.5 调度系统

调度系统是战略支柱之一，与视频融合直接关联（视频调度、应急通信）。

| 子能力 | 说明 | 依赖 |
|--------|------|------|
| 任务调度 | 工单创建→派发→执行→反馈 | EventFlow + 用户角色 |
| 视频调度 | 调度过程中的视频协同 | 视频融合 + EventFlow |
| 应急通信 | VOIP/PTT 语音 | 流媒体 + VoIP |

### 2.6 其他平台能力

| 能力 | 当前状态 | 版本规划 |
|------|---------|---------|
| DataFlow/EventFlow 引擎 | V0.1 已验证 | — |
| ProtocolAdapter | V0.1 接口已定义 | Modbus TCP → MQTT → OPC UA |
| AlarmState | V1.1 目标 | — |
| TrendService | V1.1 目标 | — |
| 流媒体 | 未开始 | V2.x |
| VoIP | 未开始 | V2.x |
| AI 工程辅助 | V0.3 规划 | — |

---

## 3. 部署层

部署层定义 Runtime 的承载形态。同一个行业应用可以在不同部署形态上运行。

| 编号 | 部署模式 | 硬件 | 状态 |
|------|---------|------|------|
| DP-01 | 本地桌面单机 | Windows/Linux x86_64 | V0.1 已验证 |
| DP-02 | 边缘工控屏 | RK3588 / ARM64 Linux | 方向已定，待验证 |
| DP-03 | 分离部署 | Frontend(PC) + Backend(服务器) | 架构已规划 |
| DP-04 | 多机集群 | K3S 容器化部署 | 架构已规划 |
| DP-05 | 云边协同 | 边缘网关 + 云平台 | 长期规划 |

**设计约束**：无论哪种部署形态，Runtime 的视觉效果必须保持一致的现代工业风格，不能在不同部署形态之间出现风格割裂。

---

## 4. 场景开发路线图

### 4.1 版本对应

| 产品版本 | 行业层 | 平台能力层 | 部署层 |
|---------|-------|-----------|--------|
| **V0.1.0.0** (已验证) | 5个样例.hy | DataFlow/EventFlow 基础 | 本地单机 |
| **V0.2.0.0** (待规划) | — | 工程校验+诊断+日志 | — |
| **V0.3.0.0** (待规划) | — | AI 工程助手 | — |
| **V1.0.0.0** (当前) | 煤矿行业模板 | 场景验证 | 本地单机 |
| **V1.1.0.0** (待规划) | 煤矿子场景深化 | AlarmState + TrendService | — |
| **V1.2.0.0** (待规划) | 煤矿7场景完整覆盖 | 视频联动基础 | 边缘部署(RK3588) |
| **V2.x** (长期) | 能源/钢铁扩展 | 调度+流媒体+VoIP | 分布式 |

### 4.2 场景资产结构

```
examples/projects/industry/<industry>/<scenario>/
├── README.md             场景说明 + tags + 页面边界
├── checklist.md          验证项
├── <scenario>.hy         运行工程文件（完整模型）
├── assets/               场景素材（SVG/QML组件）
│   └── device/           设备SVG资产（分层）
└── docs/                 设计文档/调研资料
```

### 4.3 优先级原则

1. **煤矿 P0 先做深** — 先在煤矿场景证明平台可用性，再横向扩展到其他行业
2. **能力先行** — Video Fusion、AlarmState、TrendService 等行业层依赖的平台能力先成熟
3. **设计一致性** — 每个场景必须满足工业视觉策略的 Merge Gate 要求
4. **复用优先** — 场景的工业组件（Pump/Valve/Motor/Belt/Camera）优先提炼为 shared QML 组件

---

## 附录 A: 现有基线

### V1 样例场景 (examples/projects/v1/scenarios/)

| 文件 | 对应行业场景 | 核心组件 | 状态 |
|------|------------|---------|------|
| conveyor-line-monitoring.hy | 煤矿·皮带运输(CM-03) | IndustrialMetricCard/AlarmTable/SummaryStrip | V0.1 已通过 |
| pump-station-monitoring.hy | 煤矿·泵站(CM-04) | — | 待验证 |
| silo-storage-monitoring.hy | 泛工业·料仓 | — | 待验证 |
| video-joint-monitoring.hy | 能力·视频融合 | — | 待验证 |
| power-environment-monitoring.hy | 煤矿·供电(CM-06) | — | 待验证 |
| air-compressor-station-monitoring.hy | 煤矿·压风(CM-05) | — | 待验证 |

### 行业模板骨架 (examples/projects/industry/)

| 目录 | 状态 | 下一动作 |
|------|------|---------|
| coal-mining/ (7子目录) | 骨架 + 策略已定义 | 逐步填充可运行 .hy |
| power-grid/ | 空 | 保持 |
| energy-management/ | 空 | 保持 |
| oil-gas/ | 空 | 保持 |
| security/ | 空 | 保持 |
| factory/ | 空 | 保持 |

---

## 附录 B: 市场格局（了解用，非对标）

以下仅用于了解工业应用平台领域的市场全貌，并非 Huayan 的对标对象。

| 产品类型 | 代表产品 | 与Huayan差异 |
|---------|---------|-------------|
| 传统组态SCADA | KingView(组态王)、ForceControl(力控)、RealInfo(紫金桥) | 商业授权、画面编辑器属性强。Huayan是模型驱动平台，SCADA画面只是Runtime的一个交付形态 |
| 大型工业平台 | Siemens WinCC OA、AVEVA System Platform | 企业级分布式，商业授权贵。Huayan 开源+轻量化+可嵌入 |
| 视频安防平台 | 海康 iSecure、大华 DW-SC | 偏安防，不涉足工业模型和数据流。Huayan将视频融合作为Runtime内生能力 |
| IoT平台 | ThingsBoard、华为IoT、阿里IoT | Java/Web架构、偏设备管理。Huayan Qt本地优先+工业实时性 |
| IIoT平台 | Ignition(Inductive Automation) | Java Web架构、模块化、商业授权。Huayan Qt原生+本地优先+开源 |
| 煤矿自动化 | 天玛SAM/SAC、龙软GIS、华宁集控 | 封闭专业系统。Huayan 开源的工业Runtime可对接和扩展 |
| 边缘HMI | MCGS(昆仑通态)、Weinview(威纶通) | 嵌入式商用HMI。Huayan Qt Runtime可替代其基础软件栈 |

---

## 附录 C: 创建/更新记录

| 日期 | 变更 |
|------|------|
| 2026-05-27 | 创建本文档，基于 product-definition、mining-industry-strategy、video-fusion-strategy、industrial-visual-strategy、design-language 对齐定位 |
| 2026-05-27 | 修正：去除SCADA对标叙事、明确五个战略支柱、增加设计约束（禁止科技风/大数据风/大屏风） |
