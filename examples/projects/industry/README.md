# 行业场景目录

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-30

## 行业覆盖

Huayan 行业模板覆盖 **12 个工业行业方向**，按目录分组管理。每个场景目录包含 README.md（场景说明 + tag 清单 + 页面边界）+ checklist.md（验证项）。

## 完成状态总览

| 状态 | 数量 | 说明 |
|------|------|------|
| P0/P1/P2 完整模板 | 8 | 煤矿、电力、离散制造、油气、钢铁、化工、水务、交通 - 含完整 README + 场景定义 |
| P3 占位模板 | 4 | 有色金属、建材水泥、制药、食品饮料 - 仅有入口 README，待补充 |

### 各行业详情

| # | 前缀 | 行业 | 目录 | 文件数 | 总大小 | 状态 |
|---|------|------|------|--------|--------|------|
| 1 | CM | 煤矿 | coal-mining/ | 17 | 53.7 KB | P0 |
| 2 | PG | 电力 | power-grid/ | 4 | 89.1 KB | P1 |
| 3 | DM | 离散制造 | discrete-manufacturing/ | 3 | 34.3 KB | P1 |
| 4 | OG | 油气 | oil-gas/ | 3 | 8.2 KB | P1 |
| 5 | ST | 钢铁 | steel/ | 3 | 43.0 KB | P1 |
| 6 | CH | 化工 | chemical/ | 2 | 55.9 KB | P2 |
| 7 | WT | 水务 | water/ | 2 | 11.5 KB | P2 |
| 8 | TT | 交通 | transportation/ | 2 | 54.3 KB | P2 |
| 9 | NF | 有色金属 | non-ferrous-metals/ | 1 | 0.4 KB | P3 |
| 10 | BM | 建材水泥 | building-materials-cement/ | 1 | 0.4 KB | P3 |
| 11 | PH | 制药 | pharmaceutical/ | 1 | 0.4 KB | P3 |
| 12 | FB | 食品饮料 | food-beverage/ | 1 | 0.4 KB | P3 |

> P0: 煤矿行业深度模板（7 个子场景、完整 checklist、assets/docs 骨架）
> P1: 行业模板核心 README + 至少 1 个子场景
> P2: 单场景深度模板，含 assets/docs
> P3: 占位目录，仅入口 README

## 目录结构

```
examples/projects/industry/
|-- README.md                                 # 本文件 (3.6 KB)
|-- coal-mining/                              # [CM] 煤矿
|   |-- README.md                             # 14.1 KB
|   |-- fully-mechanized/                     #   综采工作面
|   |   |-- README.md                         # 12.3 KB
|   |   |-- checklist.md
|   |   |-- assets/
|   |   +-- docs/
|   |-- driving/                              #   综掘工作面
|   |   |-- README.md                         # 3.5 KB
|   |   |-- checklist.md
|   |   |-- assets/
|   |   +-- docs/
|   |-- belt-conveyor/                        #   主运皮带
|   |   |-- README.md                         # 2.6 KB
|   |   |-- checklist.md
|   |   |-- assets/
|   |   +-- docs/
|   |-- pump-station/                         #   排水泵房
|   |   |-- README.md                         # 2.0 KB
|   |   |-- checklist.md
|   |   |-- assets/
|   |   +-- docs/
|   |-- air-compressor/                       #   压风机房
|   |   |-- README.md                         # 1.8 KB
|   |   |-- checklist.md
|   |   |-- assets/
|   |   +-- docs/
|   |-- power-supply/                         #   供电硐室
|   |   |-- README.md                         # 2.0 KB
|   |   |-- checklist.md
|   |   |-- assets/
|   |   +-- docs/
|   +-- ventilation-gas/                      #   通风瓦斯
|       |-- README.md                         # 2.7 KB
|       |-- checklist.md
|       |-- assets/
|       +-- docs/
|-- power-grid/                               # [PG] 电力
|   |-- README.md                             # 28.3 KB
|   |-- distribution-monitoring/              #   配电监控
|   |   |-- README.md                         # 9.8 KB
|   |   +-- checklist.md
|   +-- substation-monitoring/                #   变电站监控
|       +-- README.md                         # 50.4 KB
|-- discrete-manufacturing/                   # [DM] 离散制造 (原 factory/)
|   |-- README.md                             # 11.3 KB
|   +-- production-line/                      #   生产线监控
|       |-- README.md                         # 22.5 KB
|       +-- checklist.md
|-- oil-gas/                                  # [OG] 油气
|   |-- README.md                             # 2.5 KB
|   +-- pipeline-monitoring/                  #   管线监控
|       |-- README.md                         # 5.3 KB
|       +-- checklist.md
|-- steel/                                    # [ST] 钢铁
|   |-- README.md                             # 9.7 KB
|   |-- rolling-monitoring/                   #   轧线监控
|   |   |-- README.md                         # 5.3 KB
|   |   |-- assets/
|   |   +-- docs/
|   +-- production-line/                      #   生产线监控
|       +-- README.md                         # 27.9 KB
|-- chemical/                                 # [CH] 化工
|   |-- README.md                             # 22.6 KB
|   +-- reactor-monitoring/                   #   反应釜监控
|       |-- README.md                         # 33.4 KB
|       |-- assets/
|       +-- docs/
|-- water/                                    # [WT] 水务
|   |-- README.md                             # 3.7 KB
|   +-- water-treatment/                      #   水处理监控
|       |-- README.md                         # 7.8 KB
|       |-- assets/
|       +-- docs/
|-- transportation/                           # [TT] 交通
|   |-- README.md                             # 17.7 KB
|   +-- tunnel-monitoring/                    #   隧道监控
|       |-- README.md                         # 36.6 KB
|       |-- assets/
|       +-- docs/
|-- non-ferrous-metals/                       # [NF] 有色金属
|   +-- README.md                             # 0.4 KB (P3)
|-- building-materials-cement/                # [BM] 建材水泥
|   +-- README.md                             # 0.4 KB (P3)
|-- pharmaceutical/                           # [PH] 制药
|   +-- README.md                             # 0.4 KB (P3)
+-- food-beverage/                            # [FB] 食品饮料
    +-- README.md                             # 0.4 KB (P3)
```

> 注: discrete-manufacturing/ 原为 factory/，于 2026-05-30 更名以对齐 GB/T 4754-2017 行业分类标准。energy-management/（能源管理）和 security/（安防视频）此前已移入平台能力层，不再保留在行业目录中。

## 模板命名规则

- 行业目录：英文小写 + 连字符 (coal-mining、power-grid)
- 场景子目录：英文小写 + 连字符 (fully-mechanized、distribution-monitoring)
- 行业前缀：2 字母大写 (CM、PG、DM、OG、ST、CH、WT、TT、NF、BM、PH、FB)
- README：README.md
- 验证清单：checklist.md
- 工程文件 (后续)：<scenario>-v1.hy
- 组件文件 (后续)：Hy<ComponentName>.qml

## 模板结构

每个场景模板目录包含：

```
<category>/<scenario>/
|-- README.md         # 场景说明、tag 清单、页面边界
|-- checklist.md      # 验证项
|-- assets/           # 场景素材 (可选，仅首版规划)
+-- docs/             # 场景设计文档 (可选)
```

## 后续子任务

- P3 -> P1 升级：有色金属、建材水泥、制药、食品饮料 4 个行业的首版 README + checklist 定义
- 各行业子场景填充：现有 8 个 P0-P2 行业的子场景扩展 (电力变电站、钢铁生产线等)
- checklist 补齐：目前仅煤矿和电力配电监控有 checklist.md，其余行业需补充
- 行业专用组件库：泵、阀、电机、管道动画、仪表盘等 QML 组件开发
- 行业数据模拟器：各行业的 Mock DataAdapter / DataSource
- 可运行 .hy 演示：每个行业至少 1 个可加载运行的演示工程文件
- 平台能力层整合：确保能源管理、安防视频等跨行业能力可被各行业模板复用

## 关联 Issue

- #247 WBS 总索引
- #248 电力配电监控模板
- #249 能源管理监控模板 (已迁移至平台能力层)
- #265 产品定义
- #610 V1.0.0.0 Mining Template (煤矿行业深度模板)
