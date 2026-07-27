# 行业业务方案与QML原型设计

## TL;DR

> **Quick Summary**: 为12个工业行业（P0-P3）生成完整的业务方案文档（每行业1份，docs/industry-plans/）、QML可运行原型界面（每子场景多页）、Mock数据服务和同步修正.hy工程文件。
>
> **Deliverables**:
> - 12份行业业务方案文档（9章节统一大纲）
> - 16个子场景 × 多页QML原型界面
> - Mock数据服务（支持原型展示）
> - 4份P3行业知识点补充文档
> - 同步修正的.hy文件
>
> **Estimated Effort**: XL（大规模）
> **Parallel Execution**: YES - 4 waves, max 8 concurrent
> **Critical Path**: P3 README补充 → P0-P3业务方案文档 → Mock数据服务 → QML原型 → hy同步 → 注册+验证

---

## Context

### 用户需求
预设12个工业行业的：
1. 详细业务方案、功能方案（Markdown文档）
2. 对应目前实际的集控界面/工况监控界面对照（行业通用模式描述）
3. 对应的Huayan QML可运行设计原型界面

### 当前交付物基础
- 12个行业 README.md（设备清单、传感器、控制逻辑、告警、通信协议、页面边界）
- 16个 .hy 工程文件（tags + pages + items + bindingModels）
- 4个 QML 场景文件（通风、排水、反应釜、变电站）
- 10个 checklist 验证清单

### 用户决策
| 问题 | 答案 |
|------|------|
| 输出形式 | Markdown 详细方案文档（12份，9章节统一大纲） |
| 素材来源 | 行业通用模式（典型SCADA模式布局描述） |
| 原型深度 | QML可运行原型界面 |
| 覆盖范围 | 全部12行业（P0-P3） |
| 文档粒度 | 按行业（12份文档） |
| 原型粒度 | 每子场景多页完整原型 |
| hy联动 | 发现差异时同步修正（5+类广义差异） |
| 文档模板 | 9章节：行业概述/业务场景/设备清单/数据采集/控制逻辑/告警体系/通信架构/页面设计/标准引用 |
| 存放路径 | docs/industry-plans/ |
| P3处理 | 先补README再写方案 |
| 原型数据源 | Mock数据服务 |
| 大纲风格 | 沿用现有原型风格（640×600、深色背景、设备面板布局） |

### Metis审查
- **Scope OUT已定义**: 不修改Runtime/Designer引擎、不修改shared组件库、不涉及通信适配器实现、不超出12行业16子场景边界、不创建Figma设计稿
- **Test Strategy**: None + Agent QA，逐文档检查+QML加载验证+hy JSON验证+回归测试

---

## Work Objectives

### Core Objective
为12个工业行业生成业务方案文档（Markdown）+ 多页QML原型界面 + Mock数据服务 + 同步修正.hy工程文件。

### Concrete Deliverables
- `docs/industry-plans/{industry}-biz-plan.md` (×12)
- `examples/projects/industry/{industry}/{sub-scene}/*Scene.qml` (新增约32-48个QML文件)
- `examples/projects/industry/{industry}/{sub-scene}/mock/` (Mock数据服务)
- `resources.qrc` 更新
- `.hy` 文件差异修正

### Must Have
- 每份业务方案文档完整包含9章节
- 每个QML原型文件使用现有shared组件，不超过600行
- 所有新增QML文件注册到resources.qrc
- Mock数据值对齐README中的典型工况值
- 完成后不破坏现有5个QML原型和.hy文件

### Must NOT Have
- 不修改Runtime/Designer核心引擎代码
- 不修改现有shared/qml/components/组件库
- 不创建Figma/PSD设计稿
- 不超过12行业16子场景边界
- 不删除或修改resources.qrc中已有条目

---

## Verification Strategy

> ZERO HUMAN INTERVENTION - ALL verification is agent-executed.

### QA Policy
- **文档验证**: 每份文档检查9章节完整性、与README数据一致性、Markdown格式
- **QML验证**: 所有QML文件被Qt Quick加载无import/语法错误
- **resources.qrc验证**: 新增QML路径在qrc中可查
- **hy验证**: JSON格式正确、bindingModels全部指向已有tag
- **回归验证**: 完成变更后现有原型文件和.hy仍正常
- Mock数据服务验证: 数据服务可被QML原型正确加载

### 通用验收标准（所有任务适用）
每个 TODO（1-23）完成后，必须至少通过以下验证之一（对应任务类别）：
- **文档类（Tasks 1-14）**: 文件存在、章节完整、引用README数据一致
- **Mock类（Tasks 15-18）**: 数据文件存在、值域对齐README、格式正确
- **QML类（Tasks 19-22）**: QML文件可加载、组件引用正确、Mock数据连接
- **同步类（Task 23）**: hy合法JSON、qrc注册正确、回归无破坏
- **F类（F1-F4）**: 按各自描述的输出格式完成检查

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 0 (P3知识补充 — 4个P3行业，与Wave 1并行):
├── Task 1: 制药行业知识补充
├── Task 2: 食品饮料行业知识补充
├── Task 3: 建材水泥行业知识补充
└── Task 4: 有色金属行业知识补充

Wave 1 (P0-P2业务方案文档 — 8份，MAX并行):
├── Task 5-8 (Group A): 煤矿+钢铁+电力+化工 方案文档
└── Task 9-12 (Group B): 水务+交通+离散+油气 方案文档

Wave 1b (P3文档+统一审查 — 2个任务，依赖Wave 0/1):
├── Task 13: P3行业4份方案文档 (依赖 Wave 0)
└── Task 14: 文档统一性审查 (依赖 Tasks 5-13)

Wave 2 (Mock数据服务 — 16个子场景，4个并行组):
├── Task 15-18 (Groups A-D): 各行业子场景Mock数据
└── （依赖 Wave 1 完成）

Wave 3 (QML原型开发 — 16子场景×2-3页，4个并行组):
├── Task 19-22 (Groups A-D): 各行业子场景多页QML原型
└── （依赖 Wave 2）

Wave 4 (hy同步 + qrc注册 — 1个任务):
└── Task 23: hy文件差异检测与同步 + resources.qrc注册

Final Wave (4个并行验证，ALL必须APPROVE):
├── F1: 计划合规审计 (oracle)
├── F2: 文档完整性检查 (unspecified-high)
├── F3: QML原型可运行性验证 (unspecified-high)
└── F4: 回归测试+hy一致性检查 (deep)
-> Present results -> Get explicit user okay
```

---

## TODOs

### Wave 0: P3行业知识补充（4个P3行业，与Wave 1可并行启动）

- [x] 1. 制药行业 README 深化（知识补充）

  **What to do**: 基于行业公开资料补充制药行业 README 至P0-P2同等深度。内容需覆盖：主要设备型号与规格、传感器类型量程精度输出信号、控制逻辑（批次控制ISA-88、GMP CPP监控、洁净区HVAC、冻干机程序）、告警阈值体系（温度CPP±2℃、压力超限、片重超差）、通信协议（OPC UA、HART、Profinet、BACnet）、标准引用（GMP、21 CFR Part 11、GB 50457）。参考化工行业 README 的深度和结构。

  **Must NOT do**: 不修改industry/README.md行业目录总索引；不涉及QML或.hy文件

  **Agent Profile**: unspecified-high (行业知识写作)

  **Parallelization**: Can Run In Parallel with Wave 0 Tasks 0.2-0.4 and Wave 1 Tasks 1.1-1.13

  **Acceptance Criteria**:
  - [ ] README完整包含：设备清单/传感器表/控制逻辑/告警/通信协议/标准引用/页面边界
  - [ ] 与现有化工行业README同等深度

  **QA Scenarios**:
  Scenario: 文档完整性检查
    Tool: Bash (grep/count)
    Steps: count -- 检查README包含上述所有章节
    Expected Result: 每个章节均有不少于100字内容
    Evidence: .omo/evidence/task-0.1-completeness.txt

- [x] 2. 食品饮料行业 README 深化（知识补充）

  **What to do**: 同上。聚焦：原料接收、CIP清洗系统、UHT杀菌（F值≤60D）、均质压力、灌装线、HACCP CCP监控、GB 14881标准引用。参考化工行业 README 深度。

  **Acceptance Criteria**: 按全局通用验收标准（文档类）。READ ME完整包含设备/传感器/控制/告警/协议/标准/页面边界章节。

  **Agent Profile**: unspecified-high

  **Parallelization**: Can Run In Parallel with Tasks 0.1, 0.3, 0.4

- [x] 3. 建材水泥行业 README 深化（知识补充）

  **What to do**: 同上。聚焦：破碎机、原料磨、预热器分解炉（880℃）、回转窑烧成带（1450℃）、篦冷机、水泥磨、CEMS烟气监测（NOx/SO2/粉尘）、JC/T/GB 4915/GB 16780标准引用。

  **Acceptance Criteria**: 按全局通用验收标准（文档类）。

  **Agent Profile**: unspecified-high

  **Parallelization**: Can Run In Parallel with Tasks 0.1, 0.2, 0.4

- [x] 4. 有色金属行业 README 深化（知识补充）

  **What to do**: 同上。聚焦：电解铝槽系列（320kA/4.2V）、氧化铝下料、阳极效应管理、电流效率、氟化物排放、铜闪速熔炼/转炉吹炼。YS/T/GB 25465/GB 21346标准引用。

  **Acceptance Criteria**: 按全局通用验收标准（文档类）。

  **Agent Profile**: unspecified-high

  **Parallelization**: Can Run In Parallel with Tasks 0.1, 0.2, 0.3

---

### Wave 1: P0-P2 业务方案文档（8份，docs/industry-plans/）

统一模板（9章节）：

1. **行业概述** — GB/T 4754分类、产业链位置、产业规模、典型厂商
2. **业务场景** — 核心工艺流程图、关键工段说明、作业制度
3. **设备清单** — 主要设备型号/规格/关键参数表
4. **数据采集** — 传感器清单（型号/量程/精度/输出信号/采集频率/协议）
5. **控制逻辑** — 主要控制回路（PID/串级/分程/联锁）、SIS安全仪表功能
6. **告警体系** — 告警优先级（预警/告警/紧急）、阈值、自动动作、ISA-18.2分层
7. **通信架构** — 协议层次图（现场仪表→控制器→上位/MES）、网络拓扑
8. **页面设计** — 当前行业典型SCADA界面布局描述 + Huayan界面设计（多页原型设计说明）
9. **标准引用** — 国标/行标/企标清单

每份文档控制在300-500行Markdown。

- [x] 5. 煤矿行业业务方案文档（P0）

  **What to do**: 创建 docs/industry-plans/coal-mining-biz-plan.md。基于已有 coal-mining/README.md、各子场景（belt-conveyor/pump-station/ventilation-gas/gas-monitoring/drainage/safety-monitoring/变电所）README数据，按9章节统一大纲撰写。重点：煤矿安全监控AQ1029体系、国务院446号令、KJ系列系统集成、"两回路"双电源、电力/通风/排水/运输/瓦斯五大系统联动。

  **Acceptance Criteria**: 按全局通用验收标准（文档类）。文件创建于 docs/industry-plans/、9章节完整。

  **Must NOT do**: 不修改现有README文件；不创建或修改.hy/QML文件

  **Agent Profile**: deep (需要行业知识综合)

  **Parallelization**: Can Run In Parallel with Tasks 6, 7, 8 (Group A)

- [x] 6. 钢铁行业业务方案文档（P1）

  **What to do**: 创建 docs/industry-plans/steel-biz-plan.md。基于 rolling-monitoring/README.md、production-line/README.md。焦点：热连轧AGC/ATC/AWC控制、加热炉→粗轧→精轧→层冷→卷曲全流程、MES接口（PDA系统/Ethernet/IP）、YB/T冶金标准。

  **Acceptance Criteria**: 按全局通用验收标准（文档类）。

  **Agent Profile**: deep

  **Parallelization**: Can Run In Parallel with Tasks 5, 7, 8 (Group A)

- [x] 7. 电力行业业务方案文档（P1）

  **What to do**: 创建 docs/industry-plans/power-grid-biz-plan.md。基于 substation-monitoring/README.md。焦点：IEC 61850/104协议体系、主变压器监测（油色谱/局部放电/OLTC）、馈线保护（过流/速断/距离保护）、母线电压稳定、调度自动化系统SCADA/EMS、DL/T标准系列。

  **Acceptance Criteria**: 按全局通用验收标准（文档类）。

  **Agent Profile**: deep

  **Parallelization**: Can Run In Parallel with Tasks 5, 6, 8 (Group A)

- [x] 8. 化工行业业务方案文档（P2）

  **What to do**: 创建 docs/industry-plans/chemical-biz-plan.md。基于 reactor-monitoring/README.md。焦点：ISA-88批次控制、SIS安全仪表（IEC 61511/GB/T 50770）、串级PID温度控制、DCS/OPC UA架构、GB/T 50493 GDS检测、间歇反应全流程。

  **Acceptance Criteria**: 按全局通用验收标准（文档类）。

  **Agent Profile**: deep

  **Parallelization**: Can Run In Parallel with Tasks 5, 6, 7 (Group A)

- [x] 9. 水务行业业务方案文档（P2）

  **What to do**: 创建 docs/industry-plans/water-biz-plan.md。基于已有 water-treatment/README.md。焦点：混凝-沉淀-过滤-消毒全流程、加药PAC/PAM自动投加控制、滤池反冲洗联锁、清水池液位控制、SCADA/PLC集成、GB 5749/GB 18918标准。

  **Acceptance Criteria**: 按全局通用验收标准（文档类）。

  **Agent Profile**: deep

  **Parallelization**: Can Run In Parallel with Tasks 10, 11, 12 (Group B)

- [x] 10. 交通隧道行业业务方案文档（P2）

  **What to do**: 创建 docs/industry-plans/transportation-biz-plan.md。基于 tunnel-monitoring/README.md。焦点：CO/VI/NO₂检测、射流风机群组控制（分级/逆烟）、火灾报警FAS系统联动、交通信号控制、排水泵联锁、JT/T/GB/T 33660标准。

  **Acceptance Criteria**: 按全局通用验收标准（文档类）。

  **Agent Profile**: deep

  **Parallelization**: Can Run In Parallel with Tasks 9, 11, 12 (Group B)

- [x] 11. 离散制造行业业务方案文档（P2）

  **What to do**: 创建 docs/industry-plans/discrete-manufacturing-biz-plan.md。基于 production-line/README.md。焦点：CNC/MC群控、柔性产线OEE/OLE指标、MES/ERP集成（ISA-95）、ANDON安灯、AGV调度、耗能监控。

  **Acceptance Criteria**: 按全局通用验收标准（文档类）。

  **Agent Profile**: deep

  **Parallelization**: Can Run In Parallel with Tasks 9, 10, 12 (Group B)

- [x] 12. 油气行业业务方案文档（P2）

  **What to do**: 创建 docs/industry-plans/oil-gas-biz-plan.md。基于 pipeline-monitoring/README.md。焦点：管道SCADA系统（RTU/PLC）、清管器追踪、泄漏检测（负压波/质量平衡）、压力保护联锁（ESD/PSV）、SY/T/GB 50251标准。

  **Acceptance Criteria**: 按全局通用验收标准（文档类）。

  **Agent Profile**: deep

  **Parallelization**: Can Run In Parallel with Tasks 9, 10, 11 (Group B)

---

### Wave 1b: P3文档+统一审查（2个任务，依赖Wave 0/1）

- [x] 13. P3行业业务方案文档（制药+食品+建材+有色，4份）

  **What to do**: 创建 docs/industry-plans/ 下 pharma-biz-plan.md、food-beverage-biz-plan.md、cement-biz-plan.md、non-ferrous-biz-plan.md。基于 Wave 0 补充后的 P3 README 数据。制药：GMP/ISA-88/21 CFR Part 11；食品：HACCP/GB 14881；建材：JC/T/GB 4915；有色：YS/T/GB 25465。

  **Acceptance Criteria**: 按全局通用验收标准（文档类）。4个文件全部创建。

  **Agent Profile**: deep

  **Parallelization**: 等待 Tasks 1-4 (Wave 0 P3知识补充) 完成后启动

- [x] 14. 文档统一性审查

  **What to do**: 对所有12份业务方案文档做一致性校验。检查：9章节完整性、术语统一性、格式一致性、交叉链接有效性。输出审查报告。

  **Acceptance Criteria**: 审查报告输出到 docs/industry-plans/review-report.md。每份文档的缺失或问题标记为具体条目。

  **Agent Profile**: unspecified-high

  **Parallelization**: 等待 Tasks 5-13 全部完成后启动

---

### Wave 2: Mock数据服务（16个子场景）

- [x] 15. 煤矿子场景 Mock 数据（Group A: gas-monitoring/ventilation/drainage/safety-monitoring）

  **What to do**: 为煤矿4个子场景各创建 Mock 数据服务。每个场景1个JSON/JS数据文件，包含场景中定义的tags的模拟值（正常工况+告警工况），值域对齐README传感器量程。格式统一为 `{timestamp, tags: {tag_name: value}}`。

  **Acceptance Criteria**: 按全局通用验收标准（Mock类）。Mock文件存在、值对齐README、JSON格式正确。

  **Agent Profile**: unspecified-high

  **Parallelization**: Can Run In Parallel with other Wave 2 tasks (Groups B-D)

- [x] 16. 钢铁+电力子场景 Mock 数据（Group B: rolling/production/substation）

  **What to do**: 同上。钢铁：轧制力/温度/厚度等tag模拟；电力：电压/电流/频率/负荷等tag模拟。

  **Acceptance Criteria**: 按全局通用验收标准（Mock类）。

  **Agent Profile**: unspecified-high

  **Parallelization**: Can Run In Parallel with other Wave 2 tasks

- [x] 17. 化工+水务+交通+离散制造+油气 Mock 数据（Group C: 5子场景）

  **What to do**: 同上。化工：反应温度/压力/SIF状态模拟；水务：流量/浊度/余氯模拟；交通：CO/VI/风速模拟；离散：OEE/不良率/节拍模拟；油气：压力/流量/泄漏状态模拟。

  **Acceptance Criteria**: 按全局通用验收标准（Mock类）。

  **Agent Profile**: unspecified-high

  **Parallelization**: Can Run In Parallel with other Wave 2 tasks

- [x] 18. P3行业 Mock 数据（Group D: 制药+食品+建材+有色，4子场景）

  **What to do**: 同上。制药：反应釜CPP参数/批次状态模拟；食品：杀菌温度/CIP参数模拟；建材：窑温/NOx排放模拟；有色：槽电压/电流效率模拟。

  **Acceptance Criteria**: 按全局通用验收标准（Mock类）。

  **Agent Profile**: unspecified-high

  **Parallelization**: Can Run In Parallel with other Wave 2 tasks

---

### Wave 3: QML原型界面开发（16子场景 × 多页）

- [x] 19. 煤矿子场景 QML 原型（Group A: gas-monitoring/ventilation/drainage/safety-monitoring）

  **What to do**: 为煤矿4个子场景创建完整多页QML原型。参考现有 BeltConveyorScene.qml、DrainageScene.qml、VentilationScene.qml 模式。每个子场景2-3页：overview(总览) + process(工艺流程) + detail(详情/趋势)。使用现有shared组件，Mock数据绑定。每页≤600行。

  **Acceptance Criteria**: 按全局通用验收标准（QML类）。QML可加载、组件引用正确、Mock数据连接。

  **Agent Profile**: visual-engineering

  **Parallelization**: Can Run In Parallel with other Wave 3 tasks

- [x] 20. 钢铁+电力子场景 QML 原型（Group B: rolling/production/substation）

  **What to do**: 同上。钢铁：轧线纵剖布局 + 质量详情页。电力：变电站一次接线图布局 + 变压器详情 + 馈线详情。

  **Acceptance Criteria**: 按全局通用验收标准（QML类）。

  **Agent Profile**: visual-engineering

  **Parallelization**: Can Run In Parallel with other Wave 3 tasks

- [x] 21. 化工+水务+交通子场景 QML 原型（Group C: reactor/water-treatment/tunnel）

  **What to do**: 同上。化工：P&ID布局反应釜 + 批次详情 + 趋势曲线。水务：水处理流程布局 + 水质详情。交通：隧道剖面布局 + 通风详情 + 消防详情。

  **Acceptance Criteria**: 按全局通用验收标准（QML类）。

  **Agent Profile**: visual-engineering

  **Parallelization**: Can Run In Parallel with other Wave 3 tasks

- [x] 22. 离散+油气+制药+食品+建材+有色子场景 QML 原型（Group D）

  **What to do**: 同上。各子场景独立开发，分别2-3页。使用现有组件，Mock数据加载。

  **Acceptance Criteria**: 按全局通用验收标准（QML类）。

  **Agent Profile**: visual-engineering

  **Parallelization**: Can Run In Parallel with other Wave 3 tasks

---

### Wave 4: hy同步 + qrc注册 + 全量验证

- [x] 23. hy文件差异检测与同步 + resources.qrc注册

  **What to do**: 基于QML原型开发中发现的所有差异（5+类：tag缺失、page引用不匹配、bindingModel缺失、布局不一致、命名格式等），修正对应.hy文件。将所有新增QML原型文件注册到resources.qrc。每处修改记录到变更日志。

  **Acceptance Criteria**: 按全局通用验收标准（同步类）。hy合法JSON、qrc注册正确、回归无破坏。

  **Agent Profile**: unspecified-high

  **Parallelization**: 等待 Wave 3 完成后启动

---

## Final Verification Wave

> 4个验证agent并行执行。ALL必须APPROVE。向用户呈现结果并获得明确确认后完成。

- [x] F1. **计划合规审计** — `oracle`
  逐项检查12份业务方案文档的9章节完整性。检查16个子场景的QML原型文件是否存在。检查所有新QML文件已在resources.qrc注册。检查所有.hy差异已修正。
  输出: `Must Have [N/N] | Scope [N/N] | VERDICT: APPROVE/REJECT`

- [x] F2. **文档统一性审查** — `unspecified-high`
  审查12份业务方案文档：术语统一性、数据一致性（与README对齐）、格式一致性、交叉链接有效性。输出审查报告。
  **Acceptance Criteria**: 审查报告输出到 docs/industry-plans/final-review-report.md，覆盖全部12份文档的检查结果。

- [x] F3. **QML原型可运行性验证** — `unspecified-high` (+ playwright skill if UI)
  加载每个新增QML文件（qmlscene或Runtime），验证无import/语法错误。Mock数据加载正常。每个原型页面基本布局正确。输出截图 or 状态报告。
  输出: `QML files [N/N loadable] | Mock data [N/N connected] | VERDICT`
  **Acceptance Criteria**: 全部新增QML文件可加载（无import错误）。Mock数据连接正常。

- [x] F4. **回归+hy一致性检查** — `deep`
  验证现有5个QML原型仍正常。验证.hy JSON格式正确、所有bindingModels指向已有tag。输出回归报告。
  输出: `Regression [PASS/FAIL] | hy integrity [PASS/FAIL] | VERDICT`
  **Acceptance Criteria**: 回归测试无破坏。所有.hy文件合法JSON。

---

## Commit Strategy

| Batch | Files | Message |
|-------|-------|---------|
| Wave 0 | P3 README | `docs(industry): 补充P3行业知识 README` |
| Wave 1 | 12份业务方案 | `docs(industry): 新增12行业业务方案文档` |
| Wave 2 | Mock数据 | `feat(industry): 新增16子场景Mock数据服务` |
| Wave 3 | QML原型 | `feat(industry): 新增16子场景×多页QML原型` |
| Wave 4 | hy + qrc | `fix(industry): hy同步+qrc注册+回归验证` |

---

## Success Criteria

### Verification Commands
```bash
# 文档完成性
ls docs/industry-plans/*.md | wc -l       # Expected: 12

# QML文件数量
find examples/projects/industry -name "*Scene.qml" | wc -l   # Expected: >= 20

# resources.qrc注册
grep -c "examples/projects/industry" resources.qrc            # Expected: >= 25

# hy文件完整性
find examples/projects/industry -name "*.hy" | wc -l          # Expected: 16

# JSON验证
python -c "
import json, glob
for f in glob.glob('examples/projects/industry/**/*.hy', recursive=True):
    with open(f) as fh: json.load(fh)
print('All .hy files valid')
"
```

### Final Checklist
- [ ] All 12 business plan documents created with 9-chapter completeness
- [ ] All sub-scene QML prototypes created and loadable
- [ ] All new QML files registered in resources.qrc
- [ ] Mock data services created for all 16 sub-scenes
- [ ] .hy files synchronized based on prototype discrepancies
- [ ] No regression on existing 5 QML prototypes and .hy files
- [ ] Plan compliance audit passed with APPROVE verdict
