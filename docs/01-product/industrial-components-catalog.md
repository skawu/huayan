# Industrial Components 组件目录规范

> 版本：v0.1 | 最后更新：2026-05-29 | 状态：草稿
> 本规范定义 Huayan 平台的工业组件 QML 目录，对应三层场景框架之行业层"工业组件库"。
> P0 = 煤矿优先实现 | P1 = 后续扩展

---

## 1. 设计原则

### 1.1 核心原则
- **领域真实感**：工业组件应反映真实设备的视觉特征和运行逻辑
- **Asset ≠ State**：SVG/Canvas 绘制的设备图形与 QML 状态层严格分离
- **克制动画**：动画仅用于指示运行状态（旋转、流向、闪烁），不引入装饰性动效
- **P0 优先**：煤矿场景（综采/皮带/泵站/压风/供电/通风瓦斯）所需组件优先实现
- **Canvas 渲染**：现阶段使用 Qt Quick Canvas/Paint 绘制示意图形，不依赖外部 SVG 资产

### 1.2 设计约束
- 工业设备图形：简化的设备轮廓 + 关键特征指示
- 状态表达：通过颜色/闪烁/填充级别表达，不改变设备图形形状
- 禁止科技风/大数据风/大屏风/SaaS风
- 颜色系统：统一使用 IDS 颜色规范（HyStateColors）

---

## 2. 组件目录

### 2.1 HyPump — 水泵/油泵组件（P0）

**文件**：HyPump.qml
**工业领域**：煤矿排水泵房、压风机房冷却水系统、化工反应釜冷却
**SVG 资产需求**：泵体轮廓（俯视/侧视）、进出口管道示意、旋转叶片图形

**Props 接口**：
| 属性 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| flowRate | real | 0.0 | 当前流量 (m³/h) |
| dischargePressure | real | 0.0 | 出口压力 (MPa) |
| rpm | real | 0.0 | 转速 (r/min) |
| valveOpening | real | 100.0 | 出口阀门开度 (%) |
| isRunning | bool | false | 运行状态 |
| hasAlarm | bool | false | 告警状态 |
| direction | enum | Forward | Forward/Reverse 流向 |
| mediumColor | color | #2196F3 | 介质颜色（水/油/浆体） |

**状态覆盖**：
- running：叶片旋转动画 + 流向箭头流动
- stopped：叶片静止 + 流向箭头停止
- alarm：泵体红色闪烁 + 数值标红
- offline：泵体灰色半透明 + "通信中断"标签
- data-expired：数值闪烁显示"---"

**动画策略**：
- 叶片旋转：PropertyAnimation 驱动 Rotation 属性，转速关联 rpm
- 流向指示：SequentialAnimation + 虚线位移模拟流动
- 告警闪烁：ColorAnimation 红色交替

### 2.2 HyValve — 阀门组件（P0）

**文件**：HyValve.qml
**工业领域**：煤矿排水管路、供气管路、化工管道
**SVG 资产需求**：闸阀/截止阀/球阀轮廓、手轮示意、阀杆指示

**Props 接口**：
| 属性 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| opening | real | 0.0 | 开度百分比 (0-100%) |
| isManual | bool | true | 手动/自动模式 |
| isSealed | bool | true | 密封状态 |
| positionFeedback | real | 0.0 | 位置反馈值 (mm) |
| hasAlarm | bool | false | 阀位偏差告警 |
| valveType | enum | Gate | Gate/Globe/Ball |

**状态覆盖**：
- running：阀门正常调节中，开度指示随 opening 变化
- stopped：阀门固定位置，无调节动作
- alarm：阀位偏差超限（反馈与设定偏差 > 5%），红色闪烁
- offline：无法获取阀位反馈，显示"---"
- data-expired：开度数据过期，灰色显示

**动画策略**：
- 开度动画：NumberAnimation 驱动阀杆位置
- 流向变化：阀门关闭时流向动画停止
- 密封状态：密封失效时红色虚线边框

### 2.3 HyMotor — 电机组件（P0）

**文件**：HyMotor.qml
**工业领域**：煤矿皮带驱动电机、水泵电机、风机电机
**SVG 资产需求**：电机轮廓（侧视）、散热片示意、铭牌区域

**Props 接口**：
| 属性 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| current | real | 0.0 | 电流 (A) |
| temperature | real | 0.0 | 绕组温度 (℃) |
| vibration | real | 0.0 | 振动值 (mm/s) |
| rpm | real | 0.0 | 转速 (r/min) |
| power | real | 0.0 | 功率 (kW) |
| isRunning | bool | false | 运行状态 |
| hasAlarm | bool | false | 告警状态 |
| ratedCurrent | real | 100.0 | 额定电流 (A) |

**状态覆盖**：
- running：旋转指示动画 + 电流/温度实时显示
- stopped：静止 + 灰色显示
- alarm：电流超额定值或温度超限，红色闪烁
- offline：通信中断，灰色半透明
- data-expired：数据过期显示"---"

**动画策略**：
- 旋转指示：RotationAnimation + 散热风扇示意线条旋转
- 温度变化：ColorAnimation 从绿到红的渐变色条

### 2.4 HyBelt — 皮带组件（P0）

**文件**：HyBelt.qml
**工业领域**：煤矿主运皮带、综采面刮板输送机
**SVG 资产需求**：皮带轮廓（俯视/侧视）、托辊示意、驱动滚筒、张紧装置

**Props 接口**：
| 属性 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| speed | real | 0.0 | 带速 (m/s) |
| deviation | real | 0.0 | 跑偏位移 (mm) |
| isTearDetected | bool | false | 撕裂检测 |
| load | real | 0.0 | 煤流量 (t/h) |
| tension | real | 0.0 | 张紧力 (kN) |
| isRunning | bool | false | 运行状态 |
| hasAlarm | bool | false | 告警状态 |
| beltWidth | int | 1200 | 皮带宽度 (mm) |

**状态覆盖**：
- running：皮带运动方向箭头动画 + 托辊旋转
- stopped：静止 + 灰色
- alarm：跑偏超限或撕裂检测触发，红色闪烁
- offline：通信中断，灰色半透明
- data-expired：数据超时，速度显示"---"

**动画策略**：
- 运动方向：SequentialAnimation 箭头沿皮带移动
- 跑偏指示：TranslateAnimation 皮带位置偏移
- 撕裂告警：红色闪烁叉号标记

### 2.5 HyCamera — 摄像头组件（P1）

**文件**：HyCamera.qml
**工业领域**：煤矿井下视频监控、隧道监控、安防监控
**SVG 资产需求**：摄像头轮廓、云台示意、镜头指示

**Props 接口**：
| 属性 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| videoSource | url | "" | 视频流地址（占位） |
| isOnline | bool | false | 在线状态 |
| ptzPan | real | 0.0 | 水平角度 |
| ptzTilt | real | 0.0 | 垂直角度 |
| ptzZoom | real | 1.0 | 变焦倍数 |
| presets | var | [] | 预置位列表 [{name, pan, tilt, zoom}] |
| isRecording | bool | false | 录像状态 |

**状态覆盖**：
- running：视频画面正常显示（/ 灰色占位）
- stopped：无视频信号，显示"无视频"标签
- alarm：视频丢失告警
- offline：摄像头通信中断，灰色半透明

**动画策略**：
- PTZ 控制：NumberAnimation 平滑移动
- 录像指示：红色圆点闪烁动画

### 2.6 HyPipeAnimation — 管道动画组件（P1）

**文件**：HyPipeAnimation.qml
**工业领域**：排水管路、供气管路、化工管道、水处理管路
**SVG 资产需求**：管道断面轮廓

**Props 接口**：
| 属性 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| flowRate | real | 0.0 | 流量 (m³/h) |
| pressure | real | 0.0 | 压力 (MPa) |
| mediumName | string | "水" | 介质名称 |
| mediumColor | color | #2196F3 | 介质颜色 |
| direction | enum | Forward | Forward/Reverse |
| isFlowing | bool | false | 流动状态 |
| pipeWidth | int | 20 | 管道粗细 |
| hasLeak | bool | false | 泄漏检测 |

**状态覆盖**：
- running：流向动画流动 + 介质颜色填充
- stopped：静止，灰色显示
- alarm：泄漏检测触发，红色闪烁
- offline：压力数据丢失

**动画策略**：
- 流向动画：SequentialAnimation 虚线/粒子沿管道移动
- 流量关联：动画速度与 flowRate 成正比
- 泄漏指示：ParticleSystem 泄漏点粒子扩散

### 2.7 HyTank — 储罐/料仓组件（P1）

**文件**：HyTank.qml
**工业领域**：煤矿料仓、化工储罐、水处理池
**SVG 资产需求**：储罐轮廓（立式/卧式）、料仓锥形底部、进出管口

**Props 接口**：
| 属性 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| level | real | 0.0 | 液位/料位 (%) |
| capacity | real | 1000.0 | 总容量 (m³/t) |
| temperature | real | 0.0 | 温度 (℃) |
| pressure | real | 0.0 | 压力 (MPa) |
| inletFlow | real | 0.0 | 进料流量 |
| outletFlow | real | 0.0 | 出料流量 |
| hasAlarm | bool | false | 告警状态 |
| tankType | enum | Vertical | Vertical/Horizontal/Hopper |

**状态覆盖**：
- running：液位填充动画 + 实时数据
- stopped：液位静态显示
- alarm：超高位/超低位告警，红色闪烁
- offline：数据通信中断
- data-expired：液位显示"---"

**动画策略**：
- 液位填充：NumberAnimation 驱动矩形高度变化
- 进出管口：流向箭头动画关联 inletFlow/outletFlow
- 超限告警：填充区域红色闪烁

### 2.8 HyGauge — 仪表盘组件（P0）

**文件**：HyGauge.qml
**工业领域**：煤矿供电系统电流电压、压风系统压力、水泵出口压力
**SVG 资产需求**：半圆仪表盘轮廓、刻度线、指针

**Props 接口**：
| 属性 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| value | real | 0.0 | 当前值 |
| rangeMin | real | 0.0 | 量程最小值 |
| rangeMax | real | 100.0 | 量程最大值 |
| unit | string | "" | 单位 |
| alarmHigh | real | 90.0 | 高位告警阈值 |
| alarmLow | real | 10.0 | 低位告警阈值 |
| warnHigh | real | 80.0 | 高位预警阈值 |
| warnLow | real | 20.0 | 低位预警阈值 |
| decimals | int | 1 | 小数位数 |
| label | string | "" | 仪表标签 |

**状态覆盖**：
- running：指针指示当前值，正常量程区绿色
- stopped：指针归零，灰色
- alarm：指针指向告警区，红色高亮
- offline：指针无响应，半透明
- data-expired：数值闪烁

**动画策略**：
- 指针动画：NumberAnimation 驱动 Rotation，easing 曲线平滑
- 量程区间色：绿色（正常）/黄色（预警）/红色（告警）弧形分段

---

## 3. P0/P1 优先级矩阵

| 组件 | P0 煤矿 | 适用子场景 | 依赖 |
|------|---------|-----------|------|
| HyPump | ✓ P0 | pump-station, air-compressor | HyStateColors, HyPipeAnimation |
| HyValve | ✓ P0 | pump-station, fully-mechanized | HyStateColors |
| HyMotor | ✓ P0 | belt-conveyor, fully-mechanized, air-compressor | HyStateColors |
| HyBelt | ✓ P0 | belt-conveyor, fully-mechanized | HyStateColors |
| HyCamera | P1 | belt-conveyor（视频联动场景） | HyStateColors |
| HyPipeAnimation | P1 | pump-station, chemical, water | HyStateColors |
| HyTank | P1 | 料仓场景、化工场景 | HyStateColors |
| HyGauge | ✓ P0 | power-supply, pump-station, air-compressor | HyStateColors |

---

## 4. 组件依赖关系

`
HyStateColors（基类，来自 StateExpression）
├── HyPump（水泵，依赖 HyStateColors + HyPipeAnimation）
├── HyValve（阀门，依赖 HyStateColors）
├── HyMotor（电机，依赖 HyStateColors）
├── HyBelt（皮带，依赖 HyStateColors）
├── HyCamera（摄像头，依赖 HyStateColors）
├── HyPipeAnimation（管道动画，依赖 HyStateColors）
├── HyTank（储罐，依赖 HyStateColors + HyPipeAnimation）
└── HyGauge（仪表盘，依赖 HyStateColors）
`

> 所有工业组件在实现时需注册到 esources.qrc 文件中。
> 组件使用 Qt Quick Canvas/Paint 渲染示意图形，不依赖外部 SVG 资产文件。
> P0 组件优先在 Phase 1 实现，P1 组件根据扩展需求后续补充。
