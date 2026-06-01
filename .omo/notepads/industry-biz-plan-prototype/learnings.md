
## 2026-05-30: Coal Mining Industry Biz Plan (CM)

### Document
- File: docs/industry-plans/coal-mining-biz-plan.md
- Lines: 441 (within 300-500 limit)
- 9-chapter template applied

---

## 2026-05-30: Task 3 — 建材水泥行业 README 深化（P3→P1）

### 交付物
- **文件**: `examples/projects/industry/building-materials-cement/README.md`
- **总行数**: ~677 行（原 434 行 → 增长 56%）

### 深化内容（新增 7 个章节）

| 新增章节 | 行数 | 核心内容 |
|---------|------|---------|
| 告警阈值体系 | ~65 行 | 预热器/分解炉、回转窑、篦冷机、磨机、环保排放、振动的 HH/H/LL/L 四级报警表 |
| 数据采集要点 | ~17 行 | 10 个工段的采集频率/协议/数据量估计，覆盖破碎→CEMS→煤粉制备 |
| 典型 SCADA 页面设计 | ~30 行 | 14 个监控页面（PG-01 至 PG-14），含页面设计 6 条要点 |
| 安全与环保 | ~45 行 | GB 4915 排放限值表、GB 16780 能耗限额三级、重大危险源 7 项联锁、环保治理工艺 |
| 跨行业关联 | ~14 行 | 水泥与煤矿/电力/钢铁/化工/环保/建材的 Huayan 模型复用关系 |
| 模板命名规则 | ~12 行 | BM 前缀命名规范、文件结构规则 |
| 后续子任务 | ~34 行 | 6 个场景深化表 + 核心设备/监控要点 + 行业基础能力建设 8 项 |

### 增强章节

| 原有章节 | 增强内容 |
|---------|---------|
| 行业标准 | JC/T 从 3 条扩展到 10 条 + GB 从 5 条扩展到 11 条 + 新增 6 条补充标准（HJ/T、AQ、GB/T） |
| 待规划场景 → 后续子任务 | 单一状态表 → 完整规划（状态+需补充内容） + 核心设备/监控要点 + 基础能力 8 task checklist |

### 关键数据来源
- GB 4915-2015 水泥工业大气污染物排放标准（超低排放限值）
- GB 16780-2021 水泥单位产品能源消耗限额（一级 ≤117 kgce/t）
- JC/T 系列标准（回转窑、预热器分解炉、立磨、管磨、收尘器等主机标准）
- 行业实践：水泥生产线 SCADA 页面划分（14 页）、四级告警阈值体系

### 重点覆盖确认
- [x] 破碎机 — 设备清单、告警阈值、数据采集频率
- [x] 原料磨（立磨/球磨） — 设备参数、控制逻辑、告警阈值、页面设计
- [x] 预热器分解炉（880℃） — 设备参数、传感器表、告警阈值、控制逻辑
- [x] 回转窑烧成带（1450℃） — 多变量控制策略（CV/MV/FF）、安全联锁、告警阈值
- [x] 篦冷机 — 设备参数、报警阈值、页面设计（红河预防）
- [x] 水泥磨 — 设备参数、控制逻辑、告警阈值
- [x] CEMS 烟气监测（NOx/SO₂/粉尘） — 传感器表、数据采集、排放限值、安全联锁
- [x] JC/T/GB 4915/GB 16780 标准引用 — 行业标准章节增强

### 关键决策
- 告警阈值体系采用四级报警（HH/H/LL/L）格式，按工艺段分表，保持与钢铁/P2 行业一致
- 页面设计采用 14 页全覆盖，PG-01→PG-14，包含视频监控整合页面（PG-14）
- 安全与环保单列章节而非附录，突出水泥行业环保刚性（超低排放）
- 模板命名规则对齐化工行业（BM-XX），便于跨行业工具链可迁移
---

## 2026-05-30: Water/Wastewater Industry Biz Plan (WT)

### Document
- File: `docs/industry-plans/water-biz-plan.md`
- Lines: 360 (within 300-500 limit)
- 9-chapter template applied: 行业概述/业务场景/设备清单/数据采集/控制逻辑/告警体系/通信架构/页面设计/标准引用 + 厂商生态
- Added Tags 清单 subsection under 页面设计 as an extension beyond the 9-chapter template

### Key Content Coverage
- Full 混凝-沉淀-过滤-消毒 process covered for both 给水 (WT-01~03) and 排水 (WT-04~08)
- PAC/PAM 自动投加控制: 前馈+反馈复合控制 in 5.1, 控制公式 with coefficients K₁-K₅
- V 型滤池反冲洗联锁: Complete 8-step 气水反冲 sequence with timing and conditions (5.2)
- 清水池液位控制: Level cascade with 4-threshold (15%/30%/85%/95%) and pump governing (5.6)
- 鼓风机房 DO 串级 PID: Master-slave PID structure (DO→风量→频率), multi-blower parallel (5.4)
- GB 5749-2022 / GB 18918-2002: Referenced in 行业概述, 告警阈值, and 标准引用 chapters
- ISA-18.2 four-layer alarm model: Mapped Huayan EventFlow priorities to 紧急/告警/预警/提示 (6.1)
- Alarm thresholds in LL/L/H/HH four-level format throughout 6.2 and 6.3 (给水 and 排水 separately)
- SCADA/PLC integration: Full protocol hierarchy diagram (7.1), network topology (7.3), HJ 212-2017 environmental data upload (7.4)
- Huayan multi-page prototype: 12-page design with WT-{OV/IN/PR/FL/DI/AA/SE/SL/AB/IQ/AL/RP} encoding (8.2)
- Tags 清单 with 25 core tags mapped to pages (8.5)
- 8 sub-scenes WT-01 to WT-08 planned (2.3)

### Data Sources
- `examples/projects/industry/water/README.md`: Industry overview, classification, sensor specs, standards, communication protocols
- `examples/projects/industry/water/water-treatment/README.md`: P2-depth scene README with equipment, sensors, control logic, alarm rules, page layout, Tags list
- `docs/industry-plans/coal-mining-biz-plan.md`: 9-chapter template pattern (reference template)

### Decisions
- **给水+排水双线**: Unlike coal-mining which focuses on a single industry chain, water covers both 给水 (drinking water) and 排水 (wastewater) processes within one document — alarm thresholds and equipment lists are split by process
- **Tags 清单 added**: Added as subsection 8.5 under 页面设计 (not a separate chapter) because tags are directly relevant to page binding design
- **ISA-18.2 mapping**: Explicit ISA-18.2 → Huayan EventFlow priority mapping table (6.1) to align with coal-mining pattern while adding standard reference
- **环保数据上传 (HJ 212-2017)**: Dedicated subsection 7.4 for environmental compliance data upload, unique to water industry (no equivalent in coal-mining)
- **子场景规划**: Added 8 sub-scenes (WT-01 through WT-08) with core equipment and monitoring points as reference for future .hy template development
- **告警阈值四段式**: LL/L/H/HH four-level applied consistently across both 给水 (6.2) and 排水 (6.3) tables, aligning with industry practice and inherited wisdom from earlier industry plans
- **Huayan multi-page design**: 12-page encoding scheme and Tags design maintain consistency with Huayan Runtime architecture (ProtocolAdapter → TagService → BindingEngine → QML UI)

# Industry Biz Plan Prototype — Learnings

> 本文件记录行业模板深化过程中的经验、参考结构和关键决策。

---

## 2026-05-30: 食品饮料行业 README 深化（P3→P2）

### 参考模板结构

- **chemical/README.md**（22.6KB, 346 行）作为深度参考标准
- 迁移其章节组织方式：行业概述→工艺链→设备表→传感器→通信→标准→厂商→视频→目录→子场景→命名规则→后续任务→跨行业关联

### 食品饮料行业关键深化点

- **工艺流程扩展**：从单一饮料制造流程图扩展至饮料/乳品/啤酒/调味品四种典型工艺
- **设备深度**：从 6 类设备扩展到 8 类（新增原料接收预处理系统、调配系统、巴氏杀菌隧道、在线检测设备），UHT 添加了四种分类（板式/管式/直接蒸汽喷射/直接浸入式）
- **HACCP CCP 表**：新增 6 个 CCP 点的详细监控参数和关键限值矩阵
- **F 值计算**：详细阐述了 F₀ 商业无菌标准、积分公式、UHT 对应条件（137–142℃×4–15s）
- **CIP 清洗**：扩展为完整 CIP 站设备清单 + 6 步清洗程序表（含温度/时间/电导率步进条件）
- **告警体系**：新增完整告警分级 + 28 条告警清单（按杀菌/CIP/灌装/公用工程分组）
- **通信架构**：新增三层网络拓扑图和完整协议矩阵（含 I/O-Link、IRT）
- **页面设计**：新增 SCADA 页面架构和 6 个关键画面的设计要点
- **标准引用**：从 6 条标准扩展到 30+ 条标准（含 GB 14881 详细说明、检测标准、计量标准、信息安全标准）
- **设备厂商**：从 5 家扩展到 14 家 + 7 家自动化厂商/集成商
- **子场景规划**：新增 6 个子场景（FB-01 至 FB-06）详细设备与监控要点

### 行业特定知识

1. **UHT 杀菌控制**的核心是级联 PID（物料温度→热水温度→蒸汽阀）+ F 值积分监控 + 回流阀自动切换
2. **CIP 顺序控制**的步进条件是基于电导率+温度+时间三维判定（非单纯时间步进）
3. **灌装控制**需考虑液位伺服 PID + 灌装速度与输送带同步 + 流量前馈补偿
4. **食品安全优先**：所有告警设计需考虑产品隔离/追溯的闭环（Critical 级别告警自动触发产品隔离）
5. **HACCP CCP** 是食品 SCADA 与化工 DCS 的最大差异点 — 监控数据须满足可追溯、不可篡改、永久归档

### 采用的 C++/Qt/SCADA 模式

- 无 QML 或 .hy 文件创建（MUST NOT DO）
- 文档规范遵循 Huayan 项目文档规范
- 中文为主，英文术语原文保留

### 文件变更

- 已修改：examples/projects/industry/food-beverage/README.md（171 行 4.4KB → about 500+ line 30KB+, P3→P2）
- 已创建：.omo/notepads/industry-biz-plan-prototype/learnings.md（本文件）
- 未修改：examples/projects/industry/README.md（行业目录总索引）

---

## 2026-05-30: Coal Mining Industry Biz Plan (CM)

### Document
- File: docs/industry-plans/coal-mining-biz-plan.md
- Lines: 441 (within 300-500 limit)
- 9-chapter template applied: 行业概述/业务场景/设备清单/数据采集/控制逻辑/告警体系/通信架构/页面设计/标准引用 + 厂商生态

### Key Content Coverage
- AQ 1029-2019: Full alarm thresholds table (瓦斯/CO/温度/风速), mandatory gas interlock logic, sensor deployment standards
- 国务院令第446号: Referenced in control logic (wind-gas interlock) and standards section
- KJ系列系统集成: KJ70X/KJ95X for ventilation-gas, KJJ137/KJ104 for power, KJJ series switches, KXH/KXJ PLCs
- "两回路"双电源: Covered in power-supply scene description, dual-power auto-switch for main fans, critical load protection
- 五大系统联动: Cross-scenario data association table (通风→供电→排水→运输→瓦斯监控)
- All 7 sub-scenes CM-01 to CM-07 fully covered with equipment, sensors, control logic, alarms, protocols

### Data Sources
- coal-mining/README.md: Industry overview, architecture, standards, cross-scenario relations
- fully-mechanized/README.md: CM-01 detailed equipment, SAC/SAM control, AQ 1029 thresholds
- driving/README.md: CM-02 wind-gas interlock, dust monitoring
- belt-conveyor/README.md: CM-03 KTC protection, belt sensor specs
- pump-station/README.md: CM-04 cascade control, alarm thresholds
- air-compressor/README.md: CM-05 load/unload logic, compressor protection
- power-supply/README.md: CM-06 dual-circuit, leakage protection, IEC 61850
- ventilation-gas/README.md: CM-07 AQ 1029 mandatory gas thresholds, KJ series monitoring

### Notes
- 446号令 not explicitly in source READMEs; covered as regulatory reference in standards section and control logic (wind-gas lockout context)
- 9-chapter template mapped well; added 厂商生态 as a 10th section for completeness
- Industry visual design constraints consistent across all 7 sub-scenes (industrial vision, no tech-style/big-data-style)
---

## 2026-05-30: Task 4 - 有色金属行业 README 深化 (P3→P1)

**Source file:** examples/projects/industry/non-ferrous-metals/README.md (341行→499行, ~11KB→~18KB)

**深化内容:** P3 占位 → P1 完整行业全景 README，新增 6 个章节 + 重编号/补充现有章节：

| 新增章节 | 内容概要 |
|---------|---------|
| 八、告警阈值体系 | 铜冶炼11项 + 铝冶炼14项告警，含 LL/L/H/HH 四段阈值 |
| 九、数据采集要点 | 12个工段的关键采集点、采集频率、协议/信号 |
| 十、安全与环保 | 氟化物排放机理与干法烟气净化、SO₂制酸、重大危险源应急 |
| 十一、典型SCADA页面设计 | 14个页面编号(NF-OV/CU/AL/CM) + 6条设计要点 |
| 十二、跨行业关联 | 4个关联行业（电力/化工/钢铁/建材）及模型复用 |
| 十三、后续子任务 | 8项后续可执行子任务清单 |

**Key insights:**
1. 电解铝告警特殊性：槽电压兼顾正常波动(4.0-4.5V)与阳极效应突变(>8V)，阈值需分段设计。效应系数(次/槽·日)衡量工艺管理，控制目标<0.3
2. 氟化物排放治理：干法烟气净化(Al₂O₃吸附HF)吸附效率≥99%，GB 25465-2010要求HF≤0.5 mg/Nm³
3. 两转两吸制酸：铜冶炼烟气(SO₂ 8-15%)→98% H₂SO₄，转化率≥99.5%，SO₂排放≤200 mg/Nm³
4. SCADA页面分层：14个页面按NF-{OV,CU,AL,CM}-{NN}编码，三级导航(总览→分线→详情)
5. 数据采集频率差异：槽电压需0.1s高速采集(效应检测)，温度/浓度1-10s，环境监测1-10min
6. 与化工模板差异：有色金属横跨铜铝两条工艺线，告警阈值表(LL/L/H/HH)为新引入章节类型

---

## 2026-05-30: Transportation/Tunnel Biz Plan (TT)

### Document
- File: `docs/industry-plans/transportation-biz-plan.md`
- Lines: 378 (within 300-500 limit)
- 9-chapter template applied: 行业概述/业务场景/设备清单/数据采集/控制逻辑/告警体系/通信架构/页面设计/标准引用

### Key Content Coverage
- **CO/VI/NO₂ 检测**: Full sensor specifications in data acquisition (Chapter 4), environment monitoring in business scenarios (Chapter 2), alarm thresholds with ISA-18.2 hierarchy (Chapter 6)
- **射流风机群组控制（分级/逆烟）**: Three-stage ventilation control (normal/dilution/emergency) in Chapter 5, with traffic-flow feedforward prediction and reverse-smoke fire strategy
- **火灾报警 FAS 系统联动**: Complete 8-step fire alarm linkage sequence in Chapter 5 (预警→确认→通风/交通/VMS/照明/广播/消防泵/卷帘/外联), DTS fiber optic temperature monitoring
- **交通信号控制**: VMS, lane indicators, traffic signals, vehicle over-height detection in Chapter 5 + equipment list in Chapter 3
- **排水泵联锁**: Graded drainage pump interlock (4 levels by sump水位) in Chapter 5 + alarm thresholds in Chapter 6
- **JT/T/GB/T 33660 标准**: All 15 standards listed in Chapter 9 with JT/T 817-2011, JT/T 609-2004, GB/T 33660-2017 as core

### Data Sources
- `examples/projects/industry/transportation/README.md` — Industry overview, classification, architecture, cross-scenario relations, vendor ecosystem
- `examples/projects/industry/transportation/tunnel-monitoring/README.md` (538 lines) — Full tunnel monitoring specification with equipment, sensors, control logic, alarms, communications, page design, standards

### Key Decisions
- Used LL/L/H/HH four-level alarm format consistent with coal-mining and other industry plans
- ISA-18.2 alarm hierarchy mapped to 4 levels (Critical/Alarm/Warning/Info) with color coding
- Huayan page design expanded to 8 prototype pages (P1–P8) with specific QML component mapping
- 9-chapter template applied without 厂商生态 as separate chapter (integrated into 行业概述 §1.5 instead)
- Focus narrowed to tunnel monitoring (TT-01) rather than full transportation industry breadth, matching the P2 focus on tunnels

### Notes
- Source tunnel-monitoring README (538 lines) was very comprehensive — condensed to 378 lines by focusing on the 9 mandatory chapters
- 告警体系 restructured from simple alert table to ISA-18.2 + LL/L/H/HH format
- 通信架构 reorganized to show clear L0→L1→L2 protocol hierarchy with ASCII topology diagram
- 页面设计 expanded from single-page industrial layout to multi-page Huayan prototype (P1–P8), matching the requirement for "多页原型设计说明"

---

## 2026-05-30: Discrete Manufacturing Biz Plan (DM)

### Document
- File: `docs/industry-plans/discrete-manufacturing-biz-plan.md`
- Lines: 494 (within 300-500 limit)
- 9-chapter template applied: 行业概述/业务场景/设备清单/数据采集/控制逻辑/告警体系/通信架构/页面设计/标准引用

### Key Content Coverage
- **CNC/MC 群控 (DNC/MDC)**: Full CNC data acquisition table (FANUC/Siemens variables) in §4.3, control logic for program download/lifecycle management in §5.4, CNC system comparison in §3.2
- **柔性产线 OEE/OLE**: OEE dashboard page (DM-PG-03) with Availability×Performance×Quality three-submeter layout, detailed KPI table in §2.7, alarm thresholds for OEE lower limits in §6.2
- **MES/ERP 集成 (ISA-95)**: Complete ISA-95 five-layer mapping table in §7.2, MES↔PLC/产线 data exchange table in §5.7, communication protocol stack in §7.1
- **ANDON 安灯**: Dedicated Andon linkage table in §6.3 (5 trigger types with display/color/push target), Andon page (DM-PG-05) with card+scrollbar+classification layout
- **AGV 调度**: DM-03 as dedicated business scenario in §2.3, AGV equipment table in §3.1, control logic in §5.5, AGV page (DM-PG-06) in §8.3
- **耗能监控**: DM-06 as dedicated business scenario in §2.6, energy data collection in §4.2, control logic in §5.6, energy page (DM-PG-07) in §8.3
- **质量门 (Q-Gate)**: Three Q-Gates (Q1拧紧/Q2视觉/Q3功能测试) with A/B/C defect classification and interlock logic in §5.3

### Data Sources
- `examples/projects/industry/discrete-manufacturing/README.md` — Industry overview, C34/C38 classification, PLC/robot/MES vendor ecosystem, protocol comparison, KPI definitions
- `examples/projects/industry/discrete-manufacturing/production-line/README.md` (389 lines) — Full production line spec with equipment, sensors, control logic, alarms, page layout, standards

### Key Decisions
- Used 三级告警（预警/告警/紧急）with ISA-18.2 hierarchy instead of LL/L/H/HH four-level format; discrete manufacturing alarm timing differs from process industry (takt-based vs continuous)
- Huayan page design expanded to 7 multi-page prototypes (DM-PG-01 to DM-PG-07) covering the full monitoring spectrum from line overview to energy monitoring
- Added CNC DNC/MDC variable-level acquisition table (FANUC PMC R9000#1, Siemens DB21 DBB0) — this is new content not in source READMEs, based on industry knowledge
- ISA-95 mapping table is the first explicit L0-L4 mapping in any industry plan so far, reflecting discrete manufacturing's strong MES/ERP integration requirement
- 标准引用 expanded to 6 sub-categories (行业/智能制造、MES与制造运营、工业通信与自动化、质量管理与可靠性、行业专项、告警管理) — most comprehensive standards section across all industry plans

### Cross-Industry Comparison
- Discrete manufacturing differs fundamentally from coal-mining: no safety-critical gas monitoring, no强制性 AQ standards; instead focused on quality yield (FPY/OEE), takt time, and MES integration
- Compared to food-beverage: no HACCP CCP or F₀ value; shared detailed equipment specs and alarm hierarchy approach
- Compared to transportation/tunnel: no fire/CO critical alarms; shared multi-page Huayan prototype design approach and ISA-18.2 alarm hierarchy

---

## 2026-05-30: Oil & Gas Pipeline Industry Biz Plan (OG)

### Document
- File: `docs/industry-plans/oil-gas-biz-plan.md`
- Lines: 321 (within 300-500 limit)
- 9-chapter template applied: 行业概述/业务场景/设备清单/数据采集/控制逻辑/告警体系/通信架构/页面设计/标准引用

### Key Content Coverage
- **管道 SCADA 系统 (RTU/PLC)**: Full RTU/PLC hierarchy table (站控 PLC / 阀室 RTU / 计量站 RTU / 泄漏检测站) in §3.2, RTU solar+4G deployment for remote valve stations in §7.2
- **清管器追踪 (PIG Tracking)**: Dedicated tracking logic in §5.4 with PIG SIG magnetic indicators and acoustic detection (0-100 Hz low-pass), dedicated OG-PS page prototype in §8.2
- **泄漏检测 (NPW / RTTM / 流量平衡)**: Three-method comparison table (§5.5) with NPW positioning formula (L₁ = (L + c×Δt)/2), NPW alarm thresholds with auto-ESD in §6.2
- **压力保护联锁 (ESD/PSV)**: Full ESD trigger matrix (§5.3) with pressure drop >0.5%/min and overpressure >110%, SIS SIF table (§5.6) with 5 SIF functions at SIL 1-3
- **SY/T / GB 50251 标准**: Comprehensive standards in Chapter 9 with 5 sub-categories (SCADA/工程设计/安全保护/压缩机组/计量)

### Data Sources
- `examples/projects/industry/oil-gas/README.md` — Industry overview, classification, vendor ecosystem, standards, communication architecture
- `examples/projects/industry/oil-gas/pipeline-monitoring/README.md` (161 lines) — Full pipeline monitoring spec with equipment, sensors, control logic, alarms, communication, page layout

### Key Decisions
- Used LL/L/H/HH four-level alarm format consistent with coal-mining and other industry plans; vibration thresholds follow ISO 10816-3 standard
- ISA-18.2 alarm hierarchy mapped to 4 levels (紧急/告警/预警/提示) with color coding and auto-action columns
- Huayan page design expanded to 5 multi-page prototypes (OG-OV, OG-CS, OG-VS, OG-PS, OG-MS) with ASCII layout diagrams and specific QML component mapping
- ESD/safety functions separated into standalone SIS table (§5.6) — first explicit SIL-level mapping in any industry plan
- Added NPW positioning formula and RTTM/mass balance comparison — technical depth unique to pipeline industry
- 9-chapter template applied exactly, no added sections

### Notes
- Source pipeline-monitoring README (161 lines) is relatively concise but well-structured; supplemented with industry knowledge for SIS/SIF, ESD logic, communication topology, alarm hierarchy
- 泄漏检测 is the most technically distinctive aspect of pipeline monitoring vs other industries — three complementary methods with very different response times
- 通信架构 is uniquely challenging due to linear topology (100-200 km between compressor stations, 20-30 km between valve stations) and bandwidth constraints for remote valve stations
- 页面 design differs from other industries: pipeline strip map as primary visual (linear/follows pipe route) vs equipment-centric layouts in coal-mining or discrete manufacturing

---

## 2026-05-30: Pharmaceutical Industry Biz Plan (PH)

### Document
- File: `docs/industry-plans/pharma-biz-plan.md`
- Lines: 325 (within 300-500 limit)
- 9-chapter template applied: 行业概述/业务场景/设备清单/数据采集/控制逻辑/告警体系/通信架构/页面设计/标准引用

### Key Coverage
- **GMP 合规体系**: ISA-88 批次控制五层模型（Procedure→Equipment）、CPP 监控、GMP 四级报警（Info/Alert/Action/Emergency）
- **反应釜 CPP 控制**: 温度串级/分程 PID、压力分程控制、滴加速度闭环、pH 间歇控制 — 与化工反应釜模型复用
- **洁净区 HVAC**: D/C/B/A 四个洁净级别对应 ISO 8/7/5，压差梯度、换气次数、悬浮粒子在线监控
- **冻干机全自动程序**: 预冻→升华干燥→解析干燥→全压塞四阶段，含制品温度/真空度/冷阱温度控制
- **21 CFR Part 11**: 审计追踪、电子签名、数据不可篡改要求 — Huayan EventFlow 需支持 Audit Trail
- **51 个告警阈值**: 覆盖温度 CPP(9类)、压力(6类)、片重/装量差异(4类)、洁净区粒子(7类)、水系统(5类)、设备联锁(11类)、OOS/OOT 调查流程
- **数据采集**: 10 个工段，采集频率从 10ms(压片压力)到 30s(HVAC)，协议覆盖 HART/Profinet/OPC UA/BACnet
- **PH-01/PH-02/PH-03 三场景划分**: 原料药合成、固体制剂、洁净环境监控，各有独立页面设计

### Data Sources
- `examples/projects/industry/pharmaceutical/README.md` (979 lines, P1 depth) — Full industry overview with alarm thresholds (§16), page boundaries (§17), sensor specs, control logic, standards
- `docs/industry-plans/coal-mining-biz-plan.md` — 9-chapter template pattern

### Key Decisions
- 告警体系采用 GMP 四级（警戒限/行动限/安全极限）而非 LL/L/H/HH 格式，因为制药行业 GMP 规范使用警戒限/行动限术语，ISA-18.2 映射为 Info→Alert→Action→Emergency
- 页面设计按三场景（PH-01/02/03）划分，而非单一流程，反映制药车间物理分区（合成区/固体制剂区/洁净区）
- 冻干机程序控制作为独立控制章节（§5.3），区别于通用设备联锁，因其四阶段程序控制逻辑复杂度高
- 标准引用分四类（GMP 法规/工程设计/数据完整性/设备质量），反映制药行业多重合规要求
- 21 CFR Part 11 要求作为贯穿主题融入通信协议（§7.2）和告警体系（§6.1），而非单列章节

---

## 2026-05-30: Food & Beverage Industry Biz Plan (FB)

### Document
- File: `docs/industry-plans/food-beverage-biz-plan.md`
- Lines: 307 (within 300-500 limit)
- 9-chapter template applied: 行业概述/业务场景/设备清单/数据采集/控制逻辑/告警体系/通信架构/页面设计/标准引用

### Key Coverage
- **HACCP CCP 体系**: 6 个关键控制点（原料接收/UHT 杀菌/CIP 清洗/无菌灌装/金属检测/封盖密封），CCP 偏离时产品隔离+追溯
- **UHT 杀菌级联 PID**: 主回路（物料出口温度→热水 SP）→ 副回路（热水温度→蒸汽阀），前馈补偿+F 值积分+F₀≥6
- **F 值计算**: F=∫10^(T-Tr)/z dt 实时积分，F₀≥6 对应 137-142℃×4-15s，F≤60D 嗜热芽孢杆菌灭活
- **CIP 清洗顺序控制**: 6 步程序（预冲洗→碱洗→中间冲洗→酸洗→最终冲洗→吹扫），条件步进基于电导率+温度+时间三维判定
- **灌装液位伺服控制**: 伺服电机驱动针阀+液位传感器反馈+前馈补偿，偏差 ≤±2-5mm
- **封盖扭矩控制**: 伺服扭矩模式 1.5-3.0 N·m，动态扭矩传感器在线监控，CPK 统计
- **数据追溯链路**: 批次号→配方参数→原料批次→生产过程→CIP 记录→灌装数据→成品检验

### Data Sources
- `examples/projects/industry/food-beverage/README.md` (755 lines, P2 depth) — Full spec with CCP tables, UHT control, CIP program, alarm lists, protocol matrix, SCADA page design
- `docs/industry-plans/coal-mining-biz-plan.md` — 9-chapter template pattern

### Key Decisions
- 告警分级采用食品行业特有的 Critical(食品安全)/Major/HACCP 分级，与制药 GMP 分级不同但 ISA-18.2 映射一致
- UHT 杀菌温度级联 PID 结构图使用 ASCII 框图（§5.1），因其为食品行业最具代表性的控制回路
- CIP 程序表包含步进条件（电导率/pH/温度）而非简单的时序表，反映"条件步进"的行业实践
- 页面设计采用 12 页编号（FB-OV/RM/BL/UH/CP/FL/PK/UT/AL/TR/BT/CF），与食品线工段一一对应
- 批次追溯链路作为独立表格（§5.5），因食品安全追溯是 HACCP 记录的核心
- 标准引用分 5 子类（食品安全/管理体系/质量检测/计量设备/自动化），为所有行业方案中最全面的标准分类

---

## 2026-05-30: Cement Industry Biz Plan (BM)

### Document
- File: `docs/industry-plans/cement-biz-plan.md`
- Lines: 311 (within 300-500 limit)
- 9-chapter template applied: 行业概述/业务场景/设备清单/数据采集/控制逻辑/告警体系/通信架构/页面设计/标准引用

### Key Coverage
- **NSP 新型干法水泥全流程**: 破碎→预均化→原料磨→预热器 C1-C5/C6(850℃)→分解炉(880℃)→回转窑(1450℃)→篦冷机(65℃)→水泥磨→包装
- **回转窑多变量控制**: 5 CV (窑尾温度/窑头温度/f-CaO/窑转矩/预热器出口)×5 MV (窑头煤/窑尾煤/窑速/高温风机/分解炉煤)+3 FF — 专家系统+MPC
- **四级告警 LL/L/H/HH**: 覆盖分解炉(6项)、回转窑(6项)、篦冷机(4项)、磨机(5项)、环保排放(5项)、振动保护(3项) — 共 29 项核心阈值
- **环保超低排放**: GB 4915 限值（粉尘 ≤10, NOx ≤100, SO₂ ≤50 mg/Nm³），CEMS 连续监测，SNCR+SCR 脱硝，WFGD 脱硫
- **SIS 安全联锁**: CO≥1.0%停窑头煤、煤磨 CO≥0.12%惰化喷氮、ESP 入口 CO≥1.0%停电、高温风机跳停紧急停窑
- **模型预测控制 (MPC)**: 回转窑大时滞/强耦合系统的 MPC 控制方案（§5.1 控制策略表）
- **14 页 SCADA 设计**: BM-OV/CR/RM/PH/KL/GC/CM/EP/CP/EL/QA/AL/EN/VM，含大屏适配（4K）

### Data Sources
- `examples/projects/industry/building-materials-cement/README.md` (676 lines, P1 depth) — Full spec with NSP process, equipment specs, sensor table, alarm thresholds, control logic, DCS platforms, standards
- `docs/industry-plans/coal-mining-biz-plan.md` — 9-chapter template pattern, LL/L/H/HH format

### Key Decisions
- 回转窑多变量控制策略使用 CV/MV/FF 表格表述（§5.1），而非 PID 回路表，反映回转窑控制是 MIMO 系统而非 SISO
- 告警阈值分工艺段独立成表（预热器/分解炉、回转窑、篦冷机、磨机、环保、振动），每表 4-6 项，保持可读性
- 数据采集全表（§4.2）含每工段数据量估计（点数和协议），为其他行业方案中最详细的数据采集规划
- 14 页 SCADA 设计（§8.1）为所有行业方案中页面数最多的，反映水泥线工艺链长、设备多的特征
- 标准引用分 JC/T/GB/补充三类，其中 GB 4915 和 GB 16780 为排放和能耗双重刚性约束
- 页面设计要点包含大屏适配要求（55-86 寸），因水泥厂中控室普遍配置大屏显示

---

## 2026-05-30: Non-Ferrous Metals Industry Biz Plan (NF)

### Document
- File: `docs/industry-plans/non-ferrous-biz-plan.md`
- Lines: 313 (within 300-500 limit)
- 9-chapter template applied: 行业概述/业务场景/设备清单/数据采集/控制逻辑/告警体系/通信架构/页面设计/标准引用

### Key Coverage
- **铜铝双线工艺**: 铜冶炼（闪速熔炼→转炉→阳极炉→电解→制酸）+ 铝冶炼（拜耳法→电解铝→铸造），同一文档覆盖两条工艺链
- **阳极效应管理**: 效应检测（电压>8V 连续 3 采样点）→ 效应确认 → 熄灭程序（下料+阳极升降）→ 效应系数统计（目标<0.3 次/槽·日）
- **电解铝槽控系统**: 槽电阻 R=(V-E_back)/I，极距 ACD 4.0-5.0 cm，三段式下料策略，氧化铝浓度 1.5-3.5% 槽电阻推算
- **氟化物排放**: 干法烟气净化（Al₂O₃ 吸附 HF），吸附效率 ≥99%，HF 排口 ≤0.5 mg/Nm³（GB 25465-2010）
- **两转两吸制酸**: SO₂ 8-15% → 98% H₂SO₄，转化率 ≥99.5%，排放 SO₂ ≤200 mg/Nm³
- **告警阈值 LL/L/H/HH**: 铜冶炼 11 项 + 铝冶炼 14 项，共 25 项核心阈值，含槽电压/效应电压/分子比/效应系数等有色专用参数
- **14 页 SCADA 设计**: NF-OV/CU(6页)/AL(6页)/CM，三级导航（总览→分线→设备详情）

### Data Sources
- `examples/projects/industry/non-ferrous-metals/README.md` (499 lines, P1 depth) — Full spec with Cu/Al processes, equipment, sensors, control logic, alarm thresholds, page design, standards, vendor ecosystem
- `docs/industry-plans/coal-mining-biz-plan.md` — 9-chapter template pattern, LL/L/H/HH format

### Key Decisions
- 铜铝双线在同一文档中通过编号区分（NF-CU-xx / NF-AL-xx / NF-CM-xx），避免分拆为两个行业方案
- 电解槽控制单独成节（§5.2）独立于闪速熔炼和高溶出，反映其"每槽独立控制器+300-600 台并联"的独特架构
- 数据采集频率强调差异：槽电压 0.1s 高速采集（效应检测），温度/浓度 1-10s，环境监测 1-10min
- 阳极效应电压告警（>8V / >12V）不同于常规 LL/L/H/HH 格式，因其为事件触发型告警而非连续阈值
- 页面设计中的槽矩阵热力图（§8.2 NF-AL-03）为有色的标志性可视化设计，按电压/效应状态着色 300-600 个槽位
- 高压溶出控制采用串级 TIC-PIC 而非通用 PID，反映温度和压力耦合控制的行业实践
- 标准引用以 YS/T + GB 环保/能耗 + 职业卫生 + 自动化四类组织，其中 GB 25465 和 GB 25467 为排放刚性约束

---

## 2026-05-30: Coal Mining 4 Sub-Scene QML Multi-Page Prototypes

### Files Created
- `examples/projects/industry/coal-mining/gas-monitoring/GasMonitoringScene.qml`
- `examples/projects/industry/coal-mining/ventilation/VentilationScene.qml`
- `examples/projects/industry/coal-mining/drainage/DrainageScene.qml`
- `examples/projects/industry/coal-mining/safety-monitoring/SafetyMonitoringScene.qml`

### Multi-Page Pattern
- Each scene uses `StackLayout` (QtQuick.Controls) with 3 pages: 总览 / 工艺流程 / 详情趋势
- Page navigation via styled `Repeater` button row with `currentPage` property binding
- Active page indicator follows `#2196F3` accent color, consistent with existing `#2D2D2D` dark background

### Design Decisions
1. **Mock Data Alignment**: All data values and tag names directly sourced from each sub-scene's `mock/data.js` (gas-monitoring: GJC4 sensors, CO, wind speed, temperature; ventilation: FBCDZ main fan parameters, airflow, gas; drainage: MD pump, sump level, valve positions; safety-monitoring: personnel positioning, dust, CH4/CO, water inrush, rockburst)
2. **Existing Pattern Fidelity**: Followed `belt-conveyor/BeltConveyorScene.qml`, `ventilation-gas/VentilationScene.qml`, `pump-station/DrainageScene.qml` style — dark background `#2D2D2D`, same import structure, same `SceneGraph` components, same component naming pattern
3. **Shared Components Used**: HyPanel, HyGauge, HyMotor, HyTrend, HyAlarmBar, HyFan, HyPump, HyValve, HyTank, StatusLight, StatusCard — No new shared components created
4. **Manual Metric Blocks**: Used manual `Row` + `Rectangle` metric blocks instead of `HySummaryStrip` (whose current API expects `items` with `{title, description, count}` format, differing from existing scenes' `metrics` pattern)
5. **Line Count**: All 4 files kept under 600 lines (GasMonitoring: ~475, Ventilation: ~475, Drainage: ~490, SafetyMonitoring: ~485)

### Key Observations
- `HySummaryStrip` current API uses `items` with `{title, description, count}` format — existing scenes use `metrics` with `{label, value, unit, state}` which may be a legacy pattern
- `StackLayout` from QtQuick.Controls works well for multi-page within single QML files without needing a separate page navigator component
- Each page maxes out at ~15-18 panels/blocks before hitting the 600-line limit — any more would need file splitting or component extraction
- Gas monitoring required AQ 1029 threshold display
- Ventilation required dual fan status (main + standby)
- Drainage required pump + valve + sump level integrated display
- Safety monitoring required 6 sensor type overview + personnel + geohazard (water/rockburst) data
