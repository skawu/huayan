# Plan 2: 三层场景框架实施

## TL;DR

> **Quick Summary**: 基于 `scenario-three-tier-framework.md` 的三层体系，填补当前代码库与框架定义之间的全部差距。核心工作：创建 coal-mining/ 行业目录结构 → 定义 Industrial Design System 和 Industrial Components 组件目录规范 → 实现基础 QML 组件库 → 设计 SceneGraph 场景生成机制 → 集成现有 .hy 基线。
>
> **Deliverables**:
> - `examples/projects/industry/coal-mining/` 完整目录结构（7个子场景）
> - 剩余行业子场景 skeleton（steel/chemical/water/transportation）
> - 每个子场景的 README.md（场景说明+tags+页面边界）+ checklist.md（验证项）
> - Industrial Design System QML 组件库（Button/Panel/Card/Table/Trend/AlarmBar/MetricCard/SummaryStrip）
> - Industrial Components QML 组件库（Pump/Valve/Motor/Belt/Camera/PipeAnimation/Tank）
> - StateExpression QML 状态系统（运行/停止/告警/离线/数据过期）
> - SceneGraph 场景生成机制（场景模板定义 → Runtime 实例化）
> - 现有 6 个 .hy 基线文件链接到新行业目录
>
> **Estimated Effort**: Large（14 个任务，4 个 Wave）
> **Parallel Execution**: YES - 3-5 个并行每组
> **Critical Path**: Task 1 → Task 6 → Task 10 → Task 12 → F1-F4

---

## Context

### Original Request
用户完成文档治理和 Coding Agent 能力治理后，提出三个新需求之一：
> **需求 3**: 分析三层场景框架并规划落地 —— 基于 `scenario-three-tier-framework.md`（372行）定义的三层体系（部署层 / 行业层 / 平台能力层），规划从当前代码库状态到框架定义目标状态的落地路径。

### Interview Summary
**Key Decisions**:
- P0 煤矿先行：框架明确"煤矿先做深，再横向扩展"，本计划聚焦 P0 矿业场景
- 目录先行：先建完整的行业场景目录结构（README + checklist），再做 QML 组件
- 复用优先：工业组件提炼为 shared QML，不写在单个 .hy 中
- 基线衔接：已有 6 个 .hy 基线文件（conveyor-line-monitoring.hy 等）须链接到新目录
- 不覆盖：AlarmState、TrendService、Video Fusion 本阶段不实现（属 V1.1+）

**Research Findings**:
- coal-mining/ 目录：**完全不存在**（README.md 中提及结构但未创建）
- 其他行业目录：power-grid/ / energy-management/ / oil-gas/ / security/ / factory/ 均为空目录
- steel/ / chemical/ / water/ / transportation/：目录完全不存在
- Industrial Design System QML：**不存在**（框架定义 Button/Panel/Card/Table/Trend/AlarmBar 等）
- Industrial Components QML：**不存在**（框架定义 Pump/Valve/Motor/Belt/Camera 等）
- StateExpression 状态系统：**不存在**（框架定义 running/stopped/alarm/offline 等状态表达）
- SceneGraph：**不存在**（框架定义的"工业场景作为运行模型"机制未实现）
- .hy 基线：6 个文件在 `examples/projects/v1/scenarios/` 下，其中 4 个直接对应煤矿子场景

### Metis Review
Metis 已在 Plan 1 阶段完成咨询。本计划是独立的第二工作流，核心问题已通过上述调查覆盖。

---

## Work Objectives

### Core Objective
实现三层场景框架定义的 P0 煤矿场景基础，包括：行业目录结构、场景规格文档、Industrial Design System 和 Industrial Components QML 组件库、SceneGraph 场景生成机制雏形，并将现有 6 个 .hy 基线链接到新结构中。

### Concrete Deliverables
- `examples/projects/industry/coal-mining/` 完整目录（7个子场景 × README + checklist + assets/ + docs/）
- `examples/projects/industry/{steel,chemical,water,transportation}/` skeleton 目录
- `docs/01-product/industrial-design-system-catalog.md` — IDS 组件目录规范
- `docs/01-product/industrial-components-catalog.md` — 工业组件目录规范
- `docs/01-product/scene-graph-architecture.md` — SceneGraph 架构设计
- `src/IndustrialDesignSystem/` — IDS QML 组件库（8+ 组件）
- `src/IndustrialComponents/` — 工业组件 QML 库（7+ 组件）
- `src/StateExpression/` — 状态表达 QML 系统
- 6 个 .hy 基线在 industry 目录中的符号链接或引用

### Definition of Done
- [ ] coal-mining/ 7 个子场景目录全部包含 README.md 和 checklist.md
- [ ] 4 个新增行业目录全部包含 README.md
- [ ] IDS 和 Industrial Components 组件目录规范文档已创建
- [ ] SceneGraph 架构设计文档已创建
- [ ] 8 个 IDS QML 组件全部实现且可通过 Qt 6.8 QML 引擎加载
- [ ] 7 个 Industrial Components QML 组件全部实现且可加载
- [ ] StateExpression 覆盖 5 种状态（运行/停止/告警/离线/数据过期）
- [ ] 6 个 .hy 基线已链接到 industry/ 目录结构中

### Must Have
- coal-mining/ 目录结构必须与 README.md 中定义的 7 个子场景完全一致
- 每个 README.md 必须包含：场景说明、tags 清单、页面边界定义
- 每个 checklist.md 必须包含可验证的验收项
- QML 组件必须符合 Qt 6.8/CMake 的构建系统规则
- 新 .qml 文件必须在 `resources.qrc` 或 `qmldir` 中注册
- 必须遵守设计约束：禁止科技风/大数据风/大屏风/SaaS 风

### Must NOT Have (Guardrails)
- 不修改现有 v1/.hy 基线文件
- 不实现全功能 AlarmState 引擎（仅定义状态表达视觉层）
- 不实现 TrendService 引擎（仅定义趋势展示组件）
- 不触及 V2.x 能力（流媒体/VoIP/调度系统）
- 不删除或修改 `.agents/` 下任何文件
- 不引入 GPL-only 或 Commercial-only 依赖
- 不创建"技术 Demo 风格"的简单几何图形组件

---

## Verification Strategy

> **ZERO HUMAN INTERVENTION** — ALL verification is agent-executed.

### Test Decision
- **Infrastructure exists**: YES（CMake + CTest）
- **Automated tests**: 不适用（QML 组件验证通过编译+加载测试）
- **验证方法**: QML 引擎加载测试 + Visual inspection（截图）

### QA Policy
Every task MUST include agent-executed QA scenarios. Evidence saved to `.omo/evidence/task-{N}-{scenario-slug}.{ext}`.

- **QML 组件**: 使用 `qmlscene` 或 `qt6/qml` 运行时加载组件并截图
- **目录结构**: 使用 `Get-ChildItem` 验证目录存在
- **文档**: 使用 `Get-Content` + regex 验证必需章节存在

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Foundation - 4 tasks, PARALLEL):
├── Task 1: 创建 coal-mining/ 目录结构 + README + checklist [quick]
├── Task 2: 创建剩余行业子场景 skeleton [quick]
├── Task 3: 定义 Industrial Design System 组件目录规范 [deep]
└── Task 4: 定义 Industrial Components 组件目录规范 [deep]

Wave 2 (Architecture - 3 tasks, PARALLEL):
├── Task 5: 设计 SceneGraph 架构 [deep]
├── Task 6: 设计 StateExpression 状态表达规范 [deep]
└── Task 7: 实现 IDS 基础 QML 组件库 [visual-engineering]

Wave 3 (Components - 4 tasks, PARALLEL):
├── Task 8: 实现 IDS 数据展示 QML 组件 [visual-engineering]
├── Task 9: 实现 Industrial Components batch A [visual-engineering]
├── Task 10: 实现 Industrial Components batch B [visual-engineering]
└── Task 11: 实现 StateExpression QML 状态系统 [visual-engineering]

Wave 4 (Integration - 3 tasks, sequential dependencies):
├── Task 12: 链接现有 .hy 基线到新行业目录 [quick]
├── Task 13: 实现 SceneGraph 场景激活原型 [deep]
└── Task 14: 创建 belt-conveyor 完整工业场景 [visual-engineering]

Wave FINAL (Verification - 4 parallel reviews):
├── Task F1: 计划合规审计 (oracle)
├── Task F2: 代码质量审查 (unspecified-high)
├── Task F3: 真实 QA 执行 (unspecified-high + qmlskill)
└── Task F4: 范围忠诚度检查 (deep)

Critical Path: T1 → T5 → T7 → T8 → T12 → T14 → F1-F4 → user okay
Parallel Speedup: ~65% faster than sequential
Max Concurrent: 4 (Waves 1 & 3)
```

### Dependency Matrix
- **1**: — T3, 5
- **2**: — T3, 5
- **3**: — 5, 7
- **4**: — 5, 9, 10
- **5**: 1, 2, 3 — T13
- **6**: 3, 4 — T11, 13
- **7**: 3, 6 — T8, 13
- **8**: 7 — T14
- **9**: 4, 6 — T14
- **10**: 4, 6 — T14
- **11**: 6 — T13, 14
- **12**: 1 — F1, F4
- **13**: 5, 6, 7, 11 — F1, F2, F3
- **14**: 8, 9, 10, 11, 12, 13 — F1, F4

---

## TODOs

- [ ] 1. 创建 coal-mining/ 目录结构 + 7 个子场景 README + checklist.md

  **What to do**:
  - 创建 `examples/projects/industry/coal-mining/` 及 7 个子场景目录：
    - `fully-mechanized/`（综采工作面）
    - `driving/`（综掘工作面）
    - `belt-conveyor/`（主运皮带）
    - `pump-station/`（排水泵房）
    - `air-compressor/`（压风机房）
    - `power-supply/`（供电硐室）
    - `ventilation-gas/`（通风瓦斯）
  - 每个子场景创建 README.md（格式见 industry/README.md 模板要求）：
    - 场景说明（中文，2-3句描述该工业场景的用途和范围）
    - Tag 清单（关键数据点名称、类型、单位）
    - 页面边界定义（画面布局、主视觉区域、数据面板分布）
  - 每个子场景创建 checklist.md（可验证验收项）：
    - 数据流验证项（tag 值更新频率、范围）
    - 事件流验证项（告警触发、动作响应）
    - 视觉验证项（组件渲染、状态表达）
    - 交付物检查项（文档完整、资产路径正确）
  - 每个子场景创建 `assets/` 和 `docs/` 空目录作为占位

  **Must NOT do**:
  - 不在此阶段创建 .hy 工程文件（仅目录 + README + checklist）
  - 不复制现有 v1/.hy 基线到新目录（Task 12 负责链接）

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: 目录创建 + 文档填充，标准化操作，无需复杂决策
  - **Skills**: 无特殊 Skills 需求
  - **Skills Evaluated but Omitted**: N/A

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1（with Tasks 2, 3, 4）
  - **Blocks**: Tasks 3, 5
  - **Blocked By**: None

  **References**:
  - `examples/projects/industry/README.md:44-63` — 目录结构模板和命名规则
  - `docs/01-product/scenario-three-tier-framework.md:89-140` — 煤矿 7 子场景定义（编号 CM-01 到 CM-07）
  - `docs/01-product/scenario-three-tier-framework.md:306-314` — 场景资产结构模板

  **Acceptance Criteria**:
  - [ ] `Get-ChildItem -Path "examples/projects/industry/coal-mining" -Directory | Measure-Object | % { $_.Count -eq 7 }` → TRUE
  - [ ] 所有 7 个子场景目录存在 README.md 且 ≥ 1KB
  - [ ] 所有 7 个子场景目录存在 checklist.md 且 ≥ 500B
  - [ ] 所有子场景存在 assets/ 和 docs/ 目录

  **QA Scenarios**:
  ```
  Scenario: 验证 coal-mining/ 目录结构完整
    Tool: Bash（interactive_bash）
    Preconditions: 无
    Steps:
      1. `Get-ChildItem -Path "examples/projects/industry/coal-mining" -Directory | Select-Object Name`
      2. 预期输出包含 7 个名字：fully-mechanized, driving, belt-conveyor, pump-station, air-compressor, power-supply, ventilation-gas
      3. 对每个子目录：`Test-Path "examples/projects/industry/coal-mining/$name/README.md"` → True
      4. 对每个子目录：`Test-Path "examples/projects/industry/coal-mining/$name/checklist.md"` → True
      5. 对每个子目录：`Test-Path "examples/projects/industry/coal-mining/$name/assets"` → True
      6. 对每个子目录：`Test-Path "examples/projects/industry/coal-mining/$name/docs"` → True
    Expected Result: 所有检查通过
    Evidence: .omo/evidence/task-1-coal-mining-dirs.txt
  ```

- [ ] 2. 创建剩余行业子场景 skeleton

  **What to do**:
  - 创建 4 个新行业目录及子场景 skeleton：
    - `examples/projects/industry/steel/rolling-monitoring/`（轧线监控）
    - `examples/projects/industry/chemical/reactor-monitoring/`（反应釜监控）
    - `examples/projects/industry/water/water-treatment/`（水处理监控）
    - `examples/projects/industry/transportation/tunnel-monitoring/`（隧道监控）
  - 每个创建 README.md（场景说明 + tags + 页面边界，P2 级别可简化）
  - 每个创建 `assets/` 和 `docs/` 空目录

  **Must NOT do**:
  - 不给 P2 行业创建 checklist.md（保持 P2 骨架）
  - 不修改现有空目录（power-grid/energy-management/oil-gas/security/factory）

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: 标准 skeleton 创建
  - **Skills**: 无

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1（with Tasks 1, 3, 4）
  - **Blocks**: Tasks 3, 5
  - **Blocked By**: None

  **References**:
  - `examples/projects/industry/README.md` — 行业目录结构定义
  - `docs/01-product/scenario-three-tier-framework.md:163-174` — 钢铁/其他行业定义

  **Acceptance Criteria**:
  - [ ] 4 个新行业目录 + 子场景目录全部存在
  - [ ] 每个包含 README.md ≥ 500B
  - [ ] 每个包含 assets/ 和 docs/ 目录

  **QA Scenarios**:
  ```
  Scenario: 验证新增行业目录
    Tool: Bash
    Steps:
      1. 对 steel/chemical/water/transportation 各行业：
         Test-Path "examples/projects/industry/$industry/*/README.md" → True
    Expected Result: 4 个行业全部验证通过
    Evidence: .omo/evidence/task-2-industry-skeletons.txt
  ```

- [ ] 3. 定义 Industrial Design System 组件目录规范

  **What to do**:
  - 创建 `docs/01-product/industrial-design-system-catalog.md`
  - 定义以下组件规范，每个包含：组件名称（HyXxx.qml）、功能描述、Props 接口、状态覆盖、使用示例：
    - HyButton（工业按钮：正常/hover/按下/禁用/加载中）
    - HyPanel（面板容器：标题栏+内容区+状态边框）
    - HyCard（数据卡片：标题+主值+单位+趋势小图+状态条）
    - HyTable（工业数据表：行样式+状态色+冻结列+虚拟滚动）
    - HyTrend（时序趋势图：线图+柱图+区间+游标+历史回放）
    - HyAlarmBar（告警条：级别色+闪烁+确认/静音/恢复）
    - HyMetricCard（指标卡：大号数字+趋势箭头+状态背景）
    - HySummaryStrip（概览条：水平排列关键指标+状态点）
  - 每个组件注明对应的框架要求来源
  - 定义 QML 接口规范（属性命名、信号命名、状态枚举）

  **Must NOT do**:
  - 不在此阶段创建 .qml 文件（Task 7-8 负责实现）
  - 不定义非框架相关组件（避免 scope creep）

  **Recommended Agent Profile**:
  - **Category**: `deep`
    - Reason: 需要深入理解框架设计和 QML 组件架构，定义可实现的规范
  - **Skills**: 无（纯文档规范）

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1
  - **Blocks**: Tasks 5, 6, 7
  - **Blocked By**: Tasks 1, 2

  **References**:
  - `docs/01-product/scenario-three-tier-framework.md:200-228` — Runtime 人机交互界面 + 设计约束
  - `docs/01-product/scenario-three-tier-framework.md:82-85` — 场景定义（Industrial Scene）
  - `docs/01-product/industrial-visual-strategy.md` — 工业视觉策略
  - `docs/01-product/design-language.md` — 设计语言规范

  **Acceptance Criteria**:
  - [ ] `industrial-design-system-catalog.md` 文件存在且 ≥ 5KB
  - [ ] 覆盖全部 8 个组件
  - [ ] 每个组件包含：名称、Props 接口、状态覆盖、使用示例
  - [ ] 包含 QML 接口规范章节

  **QA Scenarios**:
  ```
  Scenario: 验证 IDS 目录文档
    Tool: Bash
    Steps:
      1. `Test-Path "docs/01-product/industrial-design-system-catalog.md"` → True
      2. `(Get-Item "docs/01-product/industrial-design-system-catalog.md").Length -gt 5120` → True
      3. `Select-String -Path "docs/01-product/industrial-design-system-catalog.md" -Pattern "Hy(Button|Panel|Card|Table|Trend|AlarmBar|MetricCard|SummaryStrip)" | Measure-Object | % { $_.Count -ge 8 }` → True
    Expected Result: 文档完整，8 个组件定义齐全
    Evidence: .omo/evidence/task-3-ids-catalog.txt
  ```

- [ ] 4. 定义 Industrial Components 组件目录规范

  **What to do**:
  - 创建 `docs/01-product/industrial-components-catalog.md`
  - 定义以下工业组件规范，每个包含：组件名称（HyXxx.qml）、工业领域对应、SVG 资产需求、Props 接口、状态覆盖、动画策略：
    - HyPump（水泵/油泵：旋转叶片动画 + 进出口流向指示）
    - HyValve（阀门：开度指示 + 手自动状态 + 密封状态）
    - HyMotor（电机：旋转指示 + 温度/振动 + 启停状态）
    - HyBelt（皮带：运行方向动画 + 跑偏指示 + 撕裂检测状态）
    - HyCamera（摄像头：视频占位 + PTZ 控制区 + 预置位列表）
    - HyPipeAnimation（管道：流向动画 + 介质颜色 + 流量指示）
    - HyTank（储罐/料仓：液位/料位动画 + 进出管口 + 温度/压力叠加）
    - HyGauge（仪表盘：指针 + 刻度 + 量程 + 告警区间）
  - 优先为煤矿 P0 场景设计（综采/皮带/泵站/压风/供电/通风瓦斯）

  **Must NOT do**:
  - 不在此阶段创建 .qml 文件（Task 9-10 负责实现）
  - 不包含 SVG 资产制作（仅定义资产需求）

  **Recommended Agent Profile**:
  - **Category**: `deep`
    - Reason: 工业领域知识密集，需要定义可工程化的组件接口
  - **Skills**: 无

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1
  - **Blocks**: Tasks 5, 6, 9, 10
  - **Blocked By**: None

  **References**:
  - `docs/01-product/scenario-three-tier-framework.md:200-236` — 工业组件定义 + 设计约束
  - `docs/01-product/mining-industry-strategy.md` — 煤矿行业策略
  - `docs/01-product/industrial-visual-strategy.md` — 视觉策略中的 Asset ≠ State 原则

  **Acceptance Criteria**:
  - [ ] `industrial-components-catalog.md` 文件存在且 ≥ 5KB
  - [ ] 覆盖全部 8 个组件
  - [ ] 每个组件包含：工业领域对应、Props 接口、状态覆盖、动画策略
  - [ ] 明确标注 P0 煤矿优先组件

  **QA Scenarios**:
  ```
  Scenario: 验证工业组件目录文档
    Tool: Bash
    Steps:
      1. `Test-Path "docs/01-product/industrial-components-catalog.md"` → True
      2. `(Get-Item "docs/01-product/industrial-components-catalog.md").Length -gt 5120` → True
      3. `Select-String -Path "docs/01-product/industrial-components-catalog.md" -Pattern "Hy(Pump|Valve|Motor|Belt|Camera|PipeAnimation|Tank|Gauge)" | Measure-Object | % { $_.Count -ge 8 }` → True
    Expected Result: 文档完整，8 个组件定义齐全
    Evidence: .omo/evidence/task-4-components-catalog.txt
  ```

- [ ] 5. 设计 SceneGraph 架构

  **What to do**:
  - 创建 `docs/01-product/scene-graph-architecture.md`
  - 定义 SceneGraph 的核心概念和架构：
    - SceneNode（场景节点：位置 + 尺寸 + 旋转 + 层级 + 可见性）
    - SceneTemplate（场景模板：预定义的组件组合 + 数据绑定映射）
    - SceneInstance（运行时实例：模板 + 数据源绑定 + 交互状态）
    - 场景激活流程：SceneType → TemplateSelector → DataBinder → Renderer
    - 数据绑定机制：tag path → component property 映射
  - 定义 scene definition JSON/yaml schema（表达一个场景包含哪些组件、位置、绑定）
  - 设计从 `IndustrialScene` 到 QML View 的渲染管道
  - 参考 framework.md 中的场景定义公式

  **Must NOT do**:
  - 不涉及 AlarmState/TrendService 的集成设计（V1.1+）
  - 不涉及视频融合场景的 SceneGraph 扩展（V1.2+）

  **Recommended Agent Profile**:
  - **Category**: `deep`
    - Reason: 架构设计，需要全盘考虑 Runtime 渲染架构
  - **Skills**: 无

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2（with Tasks 6, 7）
  - **Blocks**: Task 13
  - **Blocked By**: Tasks 1, 2, 3

  **References**:
  - `docs/01-product/scenario-three-tier-framework.md:75-85` — 场景定义公式
  - `docs/01-product/scenario-three-tier-framework.md:200-210` — Runtime 人机交互中的 Industrial Scene
  - `docs/01-product/business-architecture.md` — 业务架构中的 ProjectDocument 模型

  **Acceptance Criteria**:
  - [ ] `scene-graph-architecture.md` 文件存在且 ≥ 5KB
  - [ ] 包含 SceneNode / SceneTemplate / SceneInstance 定义
  - [ ] 包含 scene definition schema
  - [ ] 包含渲染管道设计图（文字描述）

  **QA Scenarios**:
  ```
  Scenario: 验证 SceneGraph 架构文档
    Tool: Bash
    Steps:
      1. `Test-Path "docs/01-product/scene-graph-architecture.md"` → True
      2. 检查文件大小 ≥ 5120B
      3. 检查关键词：SceneNode, SceneTemplate, SceneInstance, schema
    Expected Result: 文档完整
    Evidence: .omo/evidence/task-5-scenegraph.txt
  ```

- [ ] 6. 设计 StateExpression 状态表达规范

  **What to do**:
  - 创建 `docs/01-product/state-expression-spec.md`
  - 定义统一的状态表达系统，核心概念：
    - Asset ≠ State 原则（SVG 资产与 QML 状态层分离）
    - 5 种基础状态：running / stopped / alarm / offline / data-expired
    - 状态覆盖矩阵：每种状态在不同组件上的视觉表达方式
    - 状态优先级（alarm > offline > data-expired > running > stopped）
    - 过渡动画（状态切换时的颜色渐变/闪烁/呼吸）
    - 状态颜色规范（符合工业视觉策略）：
      - running: 绿色系
      - stopped: 灰色系
      - alarm: 红色系（高优先级闪烁）
      - offline: 黄色系
      - data-expired: 橙色系

  **Must NOT do**:
  - 不定义 AlarmState 引擎逻辑（仅视觉表达层）
  - 不定义事件驱动的状态转换（属 EventFlow 范围）

  **Recommended Agent Profile**:
  - **Category**: `deep`
    - Reason: 需要统一跨组件的状态表达体系
  - **Skills**: 无

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2（with Tasks 5, 7）
  - **Blocks**: Task 11
  - **Blocked By**: Tasks 3, 4

  **References**:
  - `docs/01-product/industrial-visual-strategy.md` — Asset ≠ State 原则
  - `docs/01-product/design-language.md` — 设计语言规范
  - `docs/01-product/scenario-three-tier-framework.md:200-236` — 设计约束公式

  **Acceptance Criteria**:
  - [ ] `state-expression-spec.md` 文件存在且 ≥ 3KB
  - [ ] 覆盖 5 种基础状态的视觉定义
  - [ ] 包含状态优先级和过渡动画规范
  - [ ] 定义状态颜色标准（符合工业视觉策略）

  **QA Scenarios**:
  ```
  Scenario: 验证 StateExpression 规范
    Tool: Bash
    Steps:
      1. `Test-Path "docs/01-product/state-expression-spec.md"` → True
      2. 检查 5 种状态关键词全部出现
    Expected Result: 规范完整
    Evidence: .omo/evidence/task-6-state-expr.txt
  ```

- [ ] 7. 实现 IDS 基础 QML 组件库

  **What to do**:
  - 基于 Task 3 的 IDS 组件目录规范，创建 `src/IndustrialDesignSystem/` 目录
  - 实现以下 .qml 组件（含 QML 注册到 resources.qrc 或 qmldir）：
    - `HyButton.qml` — 工业按钮组件：正常/hover/按下/禁用/加载中状态
    - `HyPanel.qml` — 面板容器：标题栏 + 内容区 + 状态边框 + 可折叠
    - `HyCard.qml` — 数据卡片：标题 + 主值 + 单位 + 趋势小图 + 状态条
    - `HyStateIndicator.qml` — 状态指示器：圆点/方点/文字三种形态，支持 5 种状态颜色
  - 每个组件必须覆盖所有定义的状态
  - 遵循 Asset ≠ State 原则（SVG 资源与状态逻辑分离）
  - 组件命名按 Huayan 规范：`Hy<ComponentName>.qml`
  - 更新 `resources.qrc` 包含新组件文件

  **Must NOT do**:
  - 不创建 HyTable/HyTrend/HyAlarmBar（Task 8 负责）
  - 不使用外部 QML 组件库依赖（纯 Qt 6.8 Quick）
  - 不包含工业组件（HyPump/HyValve 等属 Task 9-10）

  **Recommended Agent Profile**:
  - **Category**: `visual-engineering`
    - Reason: QML UI 组件实现，需要视觉质量和 Qt 工程能力
  - **Skills**: 无

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2（with Tasks 5, 6）
  - **Blocks**: Task 8
  - **Blocked By**: Task 3

  **References**:
  - `docs/01-product/industrial-design-system-catalog.md` — IDS 组件接口规范（刚创建的 Task 3 产物）
  - `docs/01-product/state-expression-spec.md` — 状态颜色和动画规范（刚创建的 Task 6 产物）
  - `docs/01-product/industrial-visual-strategy.md` — 设计约束
  - 现有 .qml 文件搜索：`qmlscene` 加载示例和 QML 模块化模式

  **Acceptance Criteria**:
  - [ ] `src/IndustrialDesignSystem/HyButton.qml` 存在且 ≥ 200 行
  - [ ] `src/IndustrialDesignSystem/HyPanel.qml` 存在且 ≥ 150 行
  - [ ] `src/IndustrialDesignSystem/HyCard.qml` 存在且 ≥ 200 行
  - [ ] `src/IndustrialDesignSystem/HyStateIndicator.qml` 存在且 ≥ 100 行
  - [ ] 所有组件在 resources.qrc 中已注册
  - [ ] `qmlscene src/IndustrialDesignSystem/HyButton.qml` 可加载无报错

  **QA Scenarios**:
  ```
  Scenario: IDS 组件 QML 加载验证
    Tool: Bash
    Preconditions: Qt 6.8 在 PATH 中
    Steps:
      1. 对每个 .qml 文件运行 `qmlscene --quit -- ${file}`（无报错退出）
      2. 验证 resources.qrc 包含 4 个新文件
    Expected Result: 所有组件可加载，无 QML 错误
    Evidence: .omo/evidence/task-7-ids-load.txt

  Scenario: IDS 组件状态覆盖验证
    Tool: Bash
    Steps:
      1. grep -c "running\|stopped\|alarm\|offline\|data-expired" 每个 .qml 文件
      2. 每个文件至少覆盖 3 种状态
    Expected Result: 组件状态覆盖达标
    Evidence: .omo/evidence/task-7-ids-states.txt
  ```

- [ ] 8. 实现 IDS 数据展示 QML 组件

  **What to do**:
  - 在 `src/IndustrialDesignSystem/` 下继续实现数据展示组件：
    - `HyTable.qml` — 工业数据表：行条纹 + 状态色列 + 列冻结 + 排序 + 虚拟滚动
    - `HyTrend.qml` — 时序趋势图：线图 + 区间填充 + 游标 + 时间范围选择
    - `HyAlarmBar.qml` — 告警条：级别色 + 闪烁动画 + 确认/静音/恢复操作
    - `HyMetricCard.qml` — 指标卡：大号数值 + 趋势箭头 + 状态背景色
    - `HySummaryStrip.qml` — 概览条：水平排列的紧凑指标行
  - 更新 `resources.qrc` 包含新组件文件
  - 遵循 StateExpression 规范的状态颜色

  **Must NOT do**:
  - 不实现 TrendService 后端（仅前端展示组件）
  - 不实现 AlarmState 引擎（仅告警条 UI 组件）

  **Recommended Agent Profile**:
  - **Category**: `visual-engineering`
    - Reason: 复杂 QML 数据可视化组件
  - **Skills**: 无

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 3（with Tasks 9, 10, 11）
  - **Blocks**: Task 14
  - **Blocked By**: Task 7

  **References**:
  - `docs/01-product/industrial-design-system-catalog.md` — 组件规范
  - `docs/01-product/state-expression-spec.md` — 状态颜色
  - `src/IndustrialDesignSystem/HyCard.qml` — 现有组件模式参考

  **Acceptance Criteria**:
  - [ ] 5 个 QML 组件全部存在且可加载
  - [ ] 全部在 resources.qrc 中注册
  - [ ] `qmlscene` 加载无 QML 错误

  **QA Scenarios**:
  ```
  Scenario: QML 加载验证
    Tool: Bash
    Steps: 对 5 个组件运行 qmlscene --quit 验证
    Expected Result: 全部无报错
    Evidence: .omo/evidence/task-8-ids-data-load.txt
  ```

- [ ] 9. 实现 Industrial Components batch A

  **What to do**:
  - 基于 Task 4 的组件目录，创建 `src/IndustrialComponents/` 目录
  - 实现煤矿 P0 优先组件 batch A：
    - `HyPump.qml` — 水泵组件：旋转叶片动画 + 进出口流向 + 运行/停止/告警状态
    - `HyValve.qml` — 阀门组件：开度指示器 + 手自动状态 + 密封状态
    - `HyMotor.qml` — 电机组件：旋转指示 + 温度/振动标签 + 启停状态
    - `HyBelt.qml` — 皮带组件：运动方向箭头动画 + 跑偏指示 + 撕裂状态
  - 使用 HyStateIndicator 来显示组件状态
  - 更新 `resources.qrc` 包含新组件

  **Must NOT do**:
  - 不使用外部 SVG 资产（用 QML Canvas/Paint 绘制示意图形）
  - 不创建动画帧超出 Qt Quick 原生能力

  **Recommended Agent Profile**:
  - **Category**: `visual-engineering`
    - Reason: 工业领域知识 + QML 图形渲染
  - **Skills**: 无

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 3（with Tasks 8, 10, 11）
  - **Blocks**: Task 14
  - **Blocked By**: Tasks 4, 6

  **References**:
  - `docs/01-product/industrial-components-catalog.md` — 组件规范
  - `docs/01-product/state-expression-spec.md` — 状态体系
  - `src/IndustrialDesignSystem/HyStateIndicator.qml` — 状态指示器重用

  **Acceptance Criteria**:
  - [ ] 4 个组件全部存在且 ≥ 150 行
  - [ ] 在 resources.qrc 中注册
  - [ ] `qmlscene` 加载无报错

  **QA Scenarios**:
  ```
  Scenario: 工业组件加载验证
    Tool: Bash
    Steps: 对 4 个组件运行 qmlscene --quit 验证
    Expected Result: 全部无报错
    Evidence: .omo/evidence/task-9-components-a.txt
  ```

- [ ] 10. 实现 Industrial Components batch B

  **What to do**:
  - 继续在 `src/IndustrialComponents/` 下实现 batch B：
    - `HyCamera.qml` — 摄像头组件：视频占位区 + PTZ 控制按钮 + 预置位列表
    - `HyPipeAnimation.qml` — 管道动画组件：流向粒子/箭头 + 介质颜色 + 流量指示
    - `HyTank.qml` — 储罐组件：液位/料位填充动画 + 进出管口 + 液位标签
    - `HyGauge.qml` — 仪表盘组件：指针动画 + 刻度线 + 量程区间色 + 告警阈值标记
  - 更新 `resources.qrc` 包含新组件

  **Must NOT do**:
  - 不创建批量 SVG 资产

  **Recommended Agent Profile**:
  - **Category**: `visual-engineering`
  - **Skills**: 无

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 3
  - **Blocks**: Task 14
  - **Blocked By**: Tasks 4, 6

  **References**:
  - `docs/01-product/industrial-components-catalog.md` — 组件规范
  - `src/IndustrialComponents/HyPump.qml` — Batch A 组件模式参考

  **Acceptance Criteria**:
  - [ ] 4 个组件全部存在且 ≥ 150 行
  - [ ] 在 resources.qrc 中注册
  - [ ] `qmlscene` 加载无报错

  **QA Scenarios**:
  ```
  Scenario: 工业组件加载验证
    Tool: Bash
    Steps: 对 4 个组件运行 qmlscene --quit 验证
    Expected Result: 全部无报错
    Evidence: .omo/evidence/task-10-components-b.txt
  ```

- [ ] 11. 实现 StateExpression QML 状态系统

  **What to do**:
  - 在 `src/StateExpression/` 目录下实现：
    - `HyStateColors.qml`（QtObject 单例）— 5 种状态颜色定义
    - `HyStateAnimations.qml`（QtObject 单例）— 状态切换过渡动画预设
    - `HyStateLayer.qml` — 状态叠加层组件（可附加到任意 Item 上，覆盖状态色+闪烁）
  - 更新 `resources.qrc` 包含新组件
  - 确保所有 IDS 和 Industrial Components 可以引用这些状态基类

  **Must NOT do**:
  - 不修改现有 IDS/Industrial Components（下游组件逐步迁移引用）

  **Recommended Agent Profile**:
  - **Category**: `visual-engineering`
    - Reason: QML 基类架构
  - **Skills**: 无

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 3
  - **Blocks**: Tasks 13, 14
  - **Blocked By**: Task 6

  **References**:
  - `docs/01-product/state-expression-spec.md` — 状态规范
  - `docs/01-product/industrial-visual-strategy.md` — Asset ≠ State 原则

  **Acceptance Criteria**:
  - [ ] 3 个 QML 文件全部存在
  - [ ] 在 resources.qrc 中注册
  - [ ] HyStateColors 包含所有 5 种状态颜色

  **QA Scenarios**:
  ```
  Scenario: StateExpression QML 加载
    Tool: Bash
    Steps: qmlscene --quit 验证 3 个组件
    Expected Result: 全部无报错
    Evidence: .omo/evidence/task-11-state-expr.txt
  ```

- [ ] 12. 链接现有 .hy 基线到新行业目录

  **What to do**:
  - 检查 `examples/projects/v1/scenarios/` 下 6 个 .hy 文件与煤矿子场景的对应关系：
    - `conveyor-line-monitoring.hy` → `coal-mining/belt-conveyor/`（CM-03）
    - `pump-station-monitoring.hy` → `coal-mining/pump-station/`（CM-04）
    - `air-compressor-station-monitoring.hy` → `coal-mining/air-compressor/`（CM-05）
    - `power-environment-monitoring.hy` → `coal-mining/power-supply/`（CM-06）
    - `silo-storage-monitoring.hy` → 泛工业料仓（暂不映射，保留在 v1/）
    - `video-joint-monitoring.hy` → 能力验证场景（暂不映射）
  - 在对应子场景 README.md 的"关联文件"章节中引用 v1/.hy 路径
  - 创建 README.md 的"基线工程映射"章节表格

  **Must NOT do**:
  - 不复制或移动 .hy 文件（仅引用，保持原有位置）
  - 不修改现有 v1/.hy 文件

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: 文档更新 + 目录引用，简单操作
  - **Skills**: 无

  **Parallelization**:
  - **Can Run In Parallel**: NO（需要 Task 1 目录就位）
  - **Parallel Group**: Wave 4（sequential）
  - **Blocks**: F1, F4
  - **Blocked By**: Task 1（coal-mining 目录）

  **References**:
  - `examples/projects/v1/scenarios/` — 6 个 .hy 基线文件
  - `docs/01-product/scenario-three-tier-framework.md:327-348` — 附录 A 基线对应表

  **Acceptance Criteria**:
  - [ ] 4 个煤矿子场景 README.md 包含"基线工程映射"章节
  - [ ] 映射表准确引用 v1/.hy 路径
  - [ ] 不创建 .hy 副本

  **QA Scenarios**:
  ```
  Scenario: 基线链接验证
    Tool: Bash
    Steps:
      1. 检查 coal-mining/belt-conveyor/README.md 包含 "conveyor-line-monitoring"
      2. 检查 coal-mining/pump-station/README.md 包含 "pump-station-monitoring"
      3. 确认原 .hy 文件未被复制：v1/scenarios/conveyor-line-monitoring.hy 仍然存在
    Expected Result: 引用正确，无重复
    Evidence: .omo/evidence/task-12-baselines.txt
  ```

- [ ] 13. 实现 SceneGraph 场景激活原型

  **What to do**:
  - 基于 Task 5 的架构设计，实现场景激活原型：
    - 创建 `src/SceneGraph/` 目录
    - `SceneTemplate.qml` — 场景模板加载器：读取场景定义（JSON/YAML），实例化组件树
    - `SceneInstance.qml` — 运行时场景实例：持有数据绑定映射，驱动组件状态更新
    - `SceneDataBinder.qml` — 数据绑定管理器：tag path ↔ component property 映射
    - `SceneRenderer.qml` — 场景渲染器：将 SceneInstance 渲染到 QML View
    - 创建 simple scene schema 验证示例（JSON 格式）
  - 实现一个最小可行原型：从 JSON 定义加载 HyButton + HyPanel 组合
  - 更新 `resources.qrc`

  **Must NOT do**:
  - 不实现完整的数据流引擎（仅前端场景激活管道）
  - 不支持嵌套/复合场景模板

  **Recommended Agent Profile**:
  - **Category**: `deep`
    - Reason: 核心架构实现，涉及 QML 动态组件加载和运行时绑定
  - **Skills**: 无

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 4（sequential）
  - **Blocks**: Task 14
  - **Blocked By**: Tasks 5, 6, 7, 11

  **References**:
  - `docs/01-product/scene-graph-architecture.md` — 架构设计
  - `src/IndustrialDesignSystem/` — 需加载的组件库
  - `src/StateExpression/` — 状态引用
  - Qt QML `Qt.createComponent()` / `IncubatorObject` API

  **Acceptance Criteria**:
  - [ ] `src/SceneGraph/` 目录存在且包含 4+ QML 文件
  - [ ] 可从 JSON 定义动态加载 HyButton + HyPanel
  - [ ] `qmlscene` 加载场景示例无报错

  **QA Scenarios**:
  ```
  Scenario: SceneGraph 动态组件加载
    Tool: Bash
    Steps:
      1. qmlscene --quit src/SceneGraph/SceneRenderer.qml
      2. 检查是否从 JSON 成功实例化组件
    Expected Result: 无报错退出
    Evidence: .omo/evidence/task-13-scenegraph.txt
  ```

- [ ] 14. 创建 belt-conveyor 完整工业场景

  **What to do**:
  - 在 `examples/projects/industry/coal-mining/belt-conveyor/` 下集成完整场景：
    - 创建 `belt-conveyor-scene.json`（场景定义：组件布局 + 数据绑定 + 状态映射）
    - 创建 `BeltConveyorScene.qml`（场景 QML：HyBelt + HyMotor + HyCamera + HyPanel + HyMetricCard 组合）
    - 在 README.md 中更新场景示意图和操作说明
    - 场景数据流：皮带速度、电机电流、跑偏状态、撕裂告警、摄像头画面占位
    - 场景必须使用 SceneGraph 场景激活机制
  - 引用 `conveyor-line-monitoring.hy` 的 tag 点表

  **Must NOT do**:
  - 不做实时数据驱动的完整 .hy 项目（仅静态场景演示）
  - 不包含视频融合的实时视频流

  **Recommended Agent Profile**:
  - **Category**: `visual-engineering`
    - Reason: 场景集成 + QML 复合组件 + 视觉验证
  - **Skills**: 无

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 4（final integration）
  - **Blocks**: F1, F4
  - **Blocked By**: Tasks 8, 9, 10, 11, 12, 13

  **References**:
  - `examples/projects/v1/scenarios/conveyor-line-monitoring.hy` — 基线工程
  - `examples/projects/industry/coal-mining/belt-conveyor/README.md` — 场景规格（Task 1）
  - `src/IndustrialComponents/HyBelt.qml` — 皮带组件
  - `src/IndustrialComponents/HyMotor.qml` — 电机组件
  - `src/IndustrialComponents/HyCamera.qml` — 摄像头组件

  **Acceptance Criteria**:
  - [ ] `belt-conveyor-scene.json` 存在且有效 JSON
  - [ ] `BeltConveyorScene.qml` 存在且 ≥ 300 行
  - [ ] 场景包含 HyBelt + HyMotor + HyCamera + HyPanel + HyMetricCard 组合
  - [ ] `qmlscene BeltConveyorScene.qml` 可加载无报错
  - [ ] 截图确认视觉效果符合工业风格（无科技风/大数据风）

  **QA Scenarios**:
  ```
  Scenario: 皮带场景加载验证
    Tool: Bash
    Steps:
      1. qmlscene --quit coal-mining/belt-conveyor/BeltConveyorScene.qml
      2. 验证 JSON schema 有效
    Expected Result: 无报错
    Evidence: .omo/evidence/task-14-belt-conveyor-load.txt

  Scenario: 视觉风格检查
    Tool: Bash / screenshot
    Steps:
      1. 截图场景渲染结果
      2. 检查是否有禁止视觉元素（蓝色光效、霓虹线条、全屏KPI卡片）
    Expected Result: 符合工业视觉策略
    Evidence: .omo/evidence/task-14-belt-conveyor-screenshot.png
  ```

---

## Final Verification Wave

- [ ] F1. **计划合规审计** — `oracle`
  逐条核对：Must Have 全部实现（coal-mining 7 子场景、README/checklist 文档、QML 组件、SceneGraph、基线链接）。Must NOT Have 不存在（不触及 v1/.hy、AlarmState、TrendService）。检查 `.omo/evidence/` 证据文件。
  输出：`Must Have [N/N] | Must NOT Have [N/N] | Tasks [N/N] | VERDICT: APPROVE/REJECT`

- [ ] F2. **质量审查** — `unspecified-high`
  检查所有 .qml 文件：Qt 6.8 QML 语法、`resources.qrc` 注册、组件命名规范（HyXxx）。检查文档完整性。检查无 AI 套话。检查设计约束合规（禁止科技风/大数据风）。
  输出：`QML Syntax [PASS/FAIL] | Resources [N/N] | Design [PASS/FAIL] | VERDICT`

- [ ] F3. **真实 QA 执行** — `unspecified-high`（+ qmlscene 技能）
  从整洁状态开始执行所有 QA 场景。逐任务执行 Evidence 要求。捕获截图验证视觉风格。检查跨任务集成：SceneGraph 能否加载 IDS + Industrial Components。
  输出：`Scenarios [N/N pass] | Integration [N/N] | VERDICT`

- [ ] F4. **范围忠诚度检查** — `deep`
  验证 diff：Task 1-2 只创建 docs+目录；Task 3-6 只创建 docs；Task 7-11 只操作 `src/{IndustrialDesignSystem,IndustrialComponents,StateExpression}/`；Task 12只修改 README；Task 13-14 只创建 SceneGraph + belt-conveyor 场景。检测跨任务污染。
  输出：`Tasks [N/N compliant] | Contamination [CLEAN/N issues] | VERDICT`

---

## Commit Strategy

| 合并组 | Task | Message | 范围 |
|--------|------|---------|------|
| 1 | 1, 2 | `feat(examples): create industry scenario directories with README and checklist` | examples/projects/industry/ |
| 2 | 3 | `docs(product): add Industrial Design System component catalog` | docs/01-product/ |
| 3 | 4 | `docs(product): add Industrial Components catalog` | docs/01-product/ |
| 4 | 5 | `docs(product): add SceneGraph architecture document` | docs/01-product/ |
| 5 | 6 | `docs(product): add StateExpression specification` | docs/01-product/ |
| 6 | 7, 8, 11 | `feat(ui): implement Industrial Design System QML component library` | src/IndustrialDesignSystem/ + src/StateExpression/ |
| 7 | 9, 10 | `feat(ui): implement Industrial Components QML library` | src/IndustrialComponents/ |
| 8 | 12 | `docs(examples): link v1 .hy baselines to coal-mining sub-scenarios` | coal-mining/ README.md |
| 9 | 13, 14 | `feat(scene): implement SceneGraph engine and belt-conveyor scene` | src/SceneGraph/ + coal-mining/belt-conveyor/ |

---

## Success Criteria

### 验证命令
```powershell
# 目录结构验证
Get-ChildItem -Path "examples/projects/industry/coal-mining" -Directory
# 预期: 7 个子目录

# 文档完整性
Get-ChildItem -Recurse -Filter "README.md" "examples/projects/industry/" | Measure-Object
# 预期: >= 11 (coal-mining 7 + 4 新行业 + 已有)

# QML 组件验证
Get-ChildItem -Recurse -Filter "*.qml" "src/IndustrialDesignSystem/" | Measure-Object
# 预期: 9 个

# resources.qrc 注册验证
Select-String -Path "*.qrc" -Pattern "Hy(Button|Panel|Card|StateIndicator|Table|Trend|AlarmBar|MetricCard|SummaryStrip|Pump|Valve|Motor|Belt|Camera|PipeAnimation|Tank|Gauge)"
# 预期: 全部匹配

# QML 语法验证
Get-ChildItem -Recurse -Filter "*.qml" "src/" | ForEach-Object { qmlscene --quit $_.FullName }
# 预期: 全部无报错
```

### 最终检查清单
- [ ] coal-mining/ 7 个子场景目录全部创建
- [ ] 4 个新行业目录全部创建
- [ ] 所有 README.md 包含场景说明 + tags + 页面边界
- [ ] 4 个可映射煤矿子场景的 README 包含基线映射表
- [ ] `industrial-design-system-catalog.md` 存在
- [ ] `industrial-components-catalog.md` 存在
- [ ] `scene-graph-architecture.md` 存在
- [ ] `state-expression-spec.md` 存在
- [ ] 9 个 IDS QML 组件全部实现
- [ ] 8 个 Industrial Components QML 组件全部实现
- [ ] 3 个 StateExpression QML 基类全部实现
- [ ] 所有新 .qml 在 resources.qrc 中注册
- [ ] `qmlscene` 验证全部组件可加载
- [ ] SceneGraph 原型可从 JSON 加载场景
- [ ] belt-conveyor 完整场景可运行
- [ ] 无 GPL-only/Commercial-only 依赖引入
- [ ] `.agents/` 未受影响

---

---

---
