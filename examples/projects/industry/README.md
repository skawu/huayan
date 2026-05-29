# 行业场景目录

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-29

## 行业覆盖

Huayan 行业模板覆盖不少于 10 个工业场景方向，按目录分组管理。每个目录包含 README.md（场景说明 + 用于的 tag 清单 + 页面边界）+ checklist.md（验证项）。

## 目录结构

```
examples/projects/industry/
├── README.md                          # 本文件
├── coal-mining/                       # 煤矿
│   ├── fully-mechanized/              #   综采工作面
│   ├── driving/                       #   综掘工作面
│   ├── belt-conveyor/                 #   主运皮带
│   ├── pump-station/                  #   排水泵房
│   ├── air-compressor/               #   压风机房
│   ├── power-supply/                  #   供电硐室
│   └── ventilation-gas/              #   通风瓦斯
├── power-grid/                        # 电力
│   └── distribution-monitoring/       #   配电监控
├── energy-management/                 # 能源 (已移入平台能力层)
│   └── energy-dashboard/              #   能源管理仪表板
├── oil-gas/                           # 油气
│   └── pipeline-monitoring/           #   管线监控
├── security/                          # 安防 (已移入平台能力层)
│   └── video-surveillance/            #   视频监控联动
├── factory/                           # 工厂
│   └── production-line/               #   生产线监控
├── steel/                             # 钢铁
│   └── rolling-monitoring/            #   轧线监控
├── chemical/                          # 化工
│   └── reactor-monitoring/            #   反应釜监控
├── water/                             # 水务
│   └── water-treatment/               #   水处理监控
└── transportation/                    # 交通
    └── tunnel-monitoring/             #   隧道监控
├── non-ferrous-metals/                # 有色金属 (P3 占位)
├── building-materials-cement/         # 建材水泥 (P3 占位)
├── pharmaceutical/                     # 制药 (P3 占位)
└── food-beverage/                      # 食品饮料 (P3 占位)
```

> **注**: energy-management/（能源管理）和 security/（安防视频）已移入平台能力层。它们不是 GB/T 4754-2017 中的独立行业分类，而是跨行业的平台数据维度。目录保留在此处仅为保持历史完整性。

## 模板命名规则

- 目录名：英文小写 + 连字符（`coal-mining`、`power-grid`）
- 场景目录：英文小写 + 连字符（`fully-mechanized`、`distribution-monitoring`）
- README：`README.md`
- 验证清单：`checklist.md`
- 工程文件（后续）：`<scenario>-v1.hy`
- 组件文件（后续）：`Hy<ComponentName>.qml`

## 模板结构

每个模板目录包含：

```text
<category>/<scenario>/
├── README.md         # 场景说明、tag 清单、页面边界
├── checklist.md      # 验证项
├── assets/           # 场景素材（可选，仅首版规划）
└── docs/             # 场景设计文档（可选）
```

## 后续子任务

- 各行业模板的详细 tag 定义和页面布局
- 行业专用组件开发（泵、阀、电机、管道动画等）
- 行业数据模拟器
- 各方向有 1 个可运行的 `.hy` 演示工程

## 关联 Issue

- #247 WBS 总索引
- #248 电力配电监控模板
- #249 能源管理监控模板
- #265 产品定义
