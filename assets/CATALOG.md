# Huayan 资产目录

> 最后更新: 2026-06-30
> 三层体系: `foundation/` → `primitives/` → `domains/`

---

## 目录结构

```
assets/
├── foundation/        设计系统层 — Token、品牌、模拟数据
│   └── tokens/            设计变量 (MASTER.md) + 测试数据 (simulated_points.json)
│
├── primitives/        通用图元层 — 跨行业可复用的矢量 SVG
│   ├── icons/              24×24 UI 图标，按功能拆 16 子目录 (92 files)
│   │   ├── ai/                 AI 能力 (诊断/置信度/建议/分析)
│   │   ├── alarm-action/       告警操作 (确认/消音/抑制/清除)
│   │   ├── asset/              资产操作 (导入/导出/映射/模板/组件)
│   │   ├── binding/            绑定动作 (触发/动作/条件/写入值/打开画面)
│   │   ├── dashboard/          仪表盘 (表盘/柱状/饼图/数字面板)
│   │   ├── device-tab/         设备模型标签页 (6 个)
│   │   ├── editor/             页面编辑器 (吸附/图层/拖拽/参考线)
│   │   ├── generic/            通用图标 (告警状态/数据流/运行时节点)
│   │   ├── menu-bar/           菜单栏 (文件/编辑/视图/工程/运行/发布/工具/帮助)
│   │   ├── navigation/         运行时导航 (总览/区域/设备/告警/趋势/视频)
│   │   ├── output-tab/         输出标签页 (问题/校验/日志/输出/仿真)
│   │   ├── project-tree/       工程树 (11 个节点)
│   │   ├── toolbar/            工具栏 (12 个操作)
│   │   ├── video/              视频控制 (播放/暂停/回放/截图/云台)
│   │   └── wizard/             点表向导 (选择文件/字段识别/校验/映射)
│   │
│   ├── devices/            64×64 工业设备图元，按技术域分 7 子类 (40 files)
│   │   ├── computing/          计算/通信类 (RTU/网关/交换机/工控机/网络节点)
│   │   ├── drive/              驱动类 (电机/风机)
│   │   ├── electrical/         电气类 (断路器/接触器/继电器/熔断器/变压器)
│   │   ├── fluid/              流体类 (泵/阀门×2/储罐/管道/变径/三通/弯头/盲板法兰/调节阀/电磁阀/执行器×2)
│   │   ├── material/           物料处理类 (输送带/破碎机/摄像头/煤仓)
│   │   ├── measure/            仪表类 (流量计/压力表/温度传感器/通用传感器/液位/振动/编码器/电流互感器)
│   │   └── mining/             煤矿类 (采煤机/液压支架/转载机)
│   │
│   ├── status/             状态指示器 (12 files, 24×24)
│   │    ├── 运行/停止/待机/离线/在线
│   │    └── 紧急报警/重要报警/一般报警 (+ 旧版告警/维护/正常/警告)
│   │
│   ├── overlay/            交互覆盖层 (6 files)
│   │    └── 设备提示/数据标签/选区框/摄像头链接/设备选中/维护条纹
│   │
│   ├── alarm/              告警 UI 组件 (4 files)
│   │    └── 确认徽标/紧急横幅/覆盖标记/堆叠卡片
│   │
│   ├── dataflow/           数据流组件 (5 files)
│   │    └── 边(正常/警告/告警) + 节点(源/目标)
│   │
│   ├── trend/              趋势图表组件 (6 files)
│   │    └── 光标/网格/图例/断层/阈值(告警/警告)
│   │
│   ├── hud/                HUD 运行时组件 (5 files)
│   │    └── 告警横幅/数据卡片/数据流边/指标卡/节点徽标
│   │
│   ├── runtime-frame/      运行时框架 (4 files)
│   │    └── 主框架/侧边导航/状态栏/顶部状态栏
│   │
│   ├── process/            工艺流程图元 (8 files)
│   │    └── 皮带段/连接点/流向箭头/管道流向/皮带秤 + 旧版 3 件
│   │
│   ├── scenes/             场景布局图 (2 files)
│   │    └── 煤矿综采面 / 煤矿运行场景
│   │
│   ├── placeholders/       占位图 (6 files)
│   │    └── 无信号/趋势背景/无数据/空告警/空页面/视频
│   │
│   ├── backgrounds/        背景纹理 (3 files)
│   └── industrial-assets/  工业资产目录 JSON (6 files)
│
├── domains/            行业层 — 特定行业的符号/场景/素材
│   ├── mine/               煤矿行业 (README + raw 资产档案)
│   ├── water/              预留
│   ├── power/              预留
│   └── chemical/           预留
│
└── models/             3D 模型
```

---

## 设计规范

| 属性 | 值 |
|------|-----|
| 图标尺寸 | 24×24 (UI 图标), 64×64 (设备图元) |
| 底色 | `#0F1621` |
| 边框 | `#223044`, 1-1.5px |
| 主色 | `#E6EEF7` (内容), `#1EA7FF` (激活), `#22C55E` (成功) |
| 警告色 | `#FFB020` (警告), `#FF4D4F` (危险) |
| 次要色 | `#6B7280` (辅助信息) |

## 命名规范

```
<域>-<类别>[-<子类>].svg

示例:
  nav-overview.svg        → 运行时导航 → 总览监控
  toolbar-run.svg         → 工具栏 → 运行
  device-valve-gate.svg   → 设备 → 闸阀
  status-alarm-critical   → 状态 → 紧急报警
```

## QRC 引用

所有 SVG 通过 `qrc:/assets/primitives/...` 路径访问：

```qml
Image { source: "qrc:/assets/primitives/icons/toolbar/run.svg" }
Image { source: "qrc:/assets/primitives/devices/drive/device-motor.svg" }
Image { source: "qrc:/assets/primitives/status/status-running.svg" }
```

## 扩展指南

新增行业资产 → `domains/<行业>/`
新增通用设备 → `primitives/devices/<技术域>/`
新增通用图标 → `primitives/icons/<功能>/`
