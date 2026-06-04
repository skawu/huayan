# Phase 2.5 Frontend UI — Demo Quality Improvement

## TL;DR

> **Quick Summary**: 将现有 water-plant-demo.hy 和 mining-production-demo.hy 从"组件齐全但 Demo 集成不完整"提升到"可对客户展示"级别。替换 7 个占位符组件为 HyTrend/HyGauge/HyPIDCanvas，接入 Tag 数据模拟器和基本交互操作，集成 HyPipeFlow 管道动效。
>
> **Deliverables**:
> - water-plant-demo.hy: 趋势/仪表/PID 全部替换 + 交互操作
> - mining-production-demo.hy: 趋势/仪表全部替换 + HyPipeFlow 管道动效 + 交互操作
> - TagDataSimulator.qml: 场景化 Tag 数据模拟器
> - 两个 Demo 达到稳定运行 10 分钟无报错
>
> **Estimated Effort**: Medium (6-8 个工作日等价)
> **Parallel Execution**: YES — 3 Waves, Wave 1 和 Wave 2 内并行
> **Critical Path**: T3(Tag模拟器) → T4(T7 → T8(收尾验证)

---

## Context

### Original Request
提升 demo 可展示性：替换占位符组件，接入动态数据，增加交互操作和动效。

### Interview Summary
**Key Discussions**:
- **Runtime 目标**: Both Huayan Runtime + Designer preview，要求双环境兼容
- **模拟器保真度**: 场景驱动模拟器，Timer + Math 实现合理变化趋势（非纯噪声）
- **交互方式**: 视觉状态变更（QML property 级别，不写回 tag 数据库）
- **成功标准**: 稳定 + 全部替换 + 交互 + 动效
- **替换策略**: 硬性全部替换，7 个占位符一个不留

**Research Findings**:
- Demo 文件路径: `examples/projects/v1/water-plant-demo.hy` (2页, 21 tags) + `mining-production-demo.hy` (3页, 18 tags)
- 七处占位符: water-plant 3处 + mining 4处（具体位置见各 task）
- HyTrend: `Huayan.Shared.Components.Display` 模块，`curves` 属性定义多曲线
- HyGauge: 同模块，`value`/`rangeMin`/`rangeMax` 属性
- HyPIDCanvas: Process 模块，`nodes`/`edges`/`deviceStateStore` 属性
- HyPipeFlow: Process 模块，`flowRate`/`critical` 属性
- 所有组件均已注册 QRC + qmldir

### Metis Review
**Identified Gaps** (addressed before planning):
- **Gap 1 — Runtime 环境**: → 已确认 Both Runtime + Designer
- **Gap 2 — 模拟器保真度**: → 场景驱动（Timer + Math 模拟合理趋势）
- **Gap 3 — 交互写路径**: → 视觉状态变更（QML property 级别）
- **Gap 4 — Demo 成功标准**: → 稳定 + 全部替换 + 交互 + 动效
- **Gap 5 — 替换策略**: → 硬性全部替换，无例外

---

## Work Objectives

### Core Objective
将两个 Demo 提升到可对客户展示级别：所有占位符组件替换为正式组件，接入动态数据模拟，增加交互操作和管道动效。

### Concrete Deliverables
- 修改后的 `examples/projects/v1/water-plant-demo.hy`
- 修改后的 `examples/projects/v1/mining-production-demo.hy`
- 新建 `examples/projects/v1/TagDataSimulator.qml`（为两 Demo 共用）
- 7 处占位符全部替换为零

### Definition of Done
- [ ] `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build` → PASS
- [ ] 两个 .hy 文件可在 Runtime 和 Designer 中加载运行
- [ ] 运行时 10 分钟无 console error/warning

### Must Have
- 所有 7 个 IndustrialMetricCard 占位符必须替换为正式组件
- Tag 数据模拟器必须产生合理变化趋势（非纯随机噪声）
- 每个 Demo 至少 2 个可交互控件（开关/设定值）

### Must NOT Have (Guardrails)
- 不修改现有 QML 组件的实现（.qml 文件本身）
- 不新增 QML 组件类型
- 不涉及 Phase 3 的后台数据通道/ACL/Persist
- 不包含物理/SCADA 逻辑
- 不修改 tag 工程配置
- 不做多语言支持
- 不做 alarm/event 集成
- 不做移动端/响应式布局
- 不做数据持久化
- 不做打印/导出功能

---

## Verification Strategy (MANDATORY)

> **ZERO HUMAN INTERVENTION** — ALL verification is agent-executed. No exceptions.

### Test Decision
- **Infrastructure exists**: YES (CMake + ctest)
- **Automated tests**: No（Demo 视觉/交互场景非业务逻辑）
- **Agent-Executed QA**: Mandatory for all tasks — build check + Runtime load test + visual verification

### QA Policy
Every task MUST include agent-executed QA scenarios.
- **Build check**: `cmake --build build` 必须通过
- **Runtime load**: Runtime 加载 .hy 文件验证无 crash
- **Visual verification**: 截图 + 确认组件正确显示（非占位符）
- **Integration check**: 跨 task 功能协同工作检测

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Foundation — 3 tasks parallel):
├── T1: water-plant — 替换 trend/gauge 占位符为 HyTrend/HyGauge [quick]
├── T2: mining — 替换 trend/gauge 占位符为 HyTrend/HyGauge [quick]
└── T3: TagDataSimulator.qml — 场景驱动 Tag 数据模拟器 [quick]

Wave 2 (Enhancement — 3 tasks parallel):
├── T4: water-plant — 替换 PID 占位符为 HyPIDCanvas [unspecified-high]
├── T5: mining — 集成 HyPipeFlow 管道流体动效 [unspecified-high]
└── T6: Demo 交互操作 — 开关切换 + 设定值变更 UI [unspecified-high]

Wave 3 (Polish — 2 tasks):
├── T7: 全 Demo 联调 + 视觉效果打磨 [visual-engineering]
├── F1-F4: Final Verification Wave [4 parallel reviewers]
    → 汇总结果 → 等待用户明确确认

Critical Path: T3 → T4 → T7 → F1-F4 → user okay
Parallel Speedup: ~60% faster than sequential
Max Concurrent: 3 (Wave 1 & Wave 2)
```

### Dependency Matrix

- **T1**: None - Wave 1, 1
- **T2**: None - Wave 1, 1
- **T3**: None - Wave 1, 1
- **T4**: T1, T3 - Wave 2, 1
- **T5**: T2, T3 - Wave 2, 1
- **T6**: T3 - Wave 2, 1
- **T7**: T4, T5, T6 - Wave 3, 1
- **F1**: T7
- **F2**: T7
- **F3**: T7
- **F4**: T7

### Agent Dispatch Summary

- **Wave 1**: 3 agents — all `quick`
- **Wave 2**: 3 agents — `unspecified-high`, `unspecified-high`, `unspecified-high`
- **Wave 3**: 1 agent — `visual-engineering`
- **FINAL**: 4 agents parallel — `oracle`, `unspecified-high`, `unspecified-high`, `deep`

---

## TODOs

- [x] 1. **water-plant-demo: 替换 trend/gauge 占位符为 HyTrend/HyGauge**

  **What to do**:
  - 编辑 `examples/projects/v1/water-plant-demo.hy`
  - 找到 ID `pr-trend-flow` 的 IndustrialMetricCard 占位 → 替换为 `HyTrend` 实例
    - 配置 `curves` 属性绑定 3 个水厂流量 tag（如 `WT-001`, `WT-002`, `WT-003`）
    - 设置 `width`, `height` 保持与占位符一致
    - 保留占位符原有的 `x`/`y`/`Layout` 布局上下文
  - 找到 ID `pr-gauge-ph` 的 IndustrialMetricCard 占位 → 替换为 `HyGauge` 实例
    - 配置 `value` 绑定到 pH tag（如 `WT-004-pH`）
    - 设置 `rangeMin: 0`, `rangeMax: 14`（pH 量程）
    - 设置 `title: "pH Value"` 或从原占位符继承文本
  - 确保 import 路径包含 `Huayan.Shared.Components.Display`（如缺失则添加）
  - **不修改**其他区域的 IndustrialMetricCard（总览区的卡片不要碰）
  - 保留原 Demo 的页面结构、导航、Tag 绑定不变

  **Must NOT do**:
  - 不修改 HyTrend/HyGauge 组件本身的 .qml 文件
  - 不改变 Demo 的 tag 定义或增加新 tag
  - 不删除非占位符区域的 IndustrialMetricCard

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: Demo .hy 文件的 QML 编辑任务，范围明确，无新代码生成
  - **Skills**: None required

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with T2, T3)
  - **Blocks**: T4
  - **Blocked By**: None

  **References**:
  - `examples/projects/v1/water-plant-demo.hy` — 目标 Demo 文件，查找 `pr-trend-flow` 和 `pr-gauge-ph` 占位 ID
  - `shared/qml/components/display/HyTrend.qml` — HyTrend 组件 API（`curves` 属性用法）
  - `shared/qml/components/display/HyGauge.qml` — HyGauge 组件 API（`value`/`rangeMin`/`rangeMax` 用法）
  - `shared/qml/components/display/qmldir` — 确认 `Huayan.Shared.Components.Display` 模块声明

  **Acceptance Criteria**:

  **QA Scenarios (MANDATORY)**:

  ```
  Scenario: Trend 区域替换确认
    Tool: Bash (grep/ast_grep_search)
    Preconditions: 文件已修改
    Steps:
      1. grep -c "HyTrend" examples/projects/v1/water-plant-demo.hy → ≥ 1
      2. grep "pr-trend-flow" examples/projects/v1/water-plant-demo.hy → 确认该 ID 组件类型为 HyTrend 而非 IndustrialMetricCard
    Expected Result: pr-trend-flow 区域从 IndustrialMetricCard 替换为 HyTrend
    Evidence: .omo/evidence/task-1-trend-replaced.txt

  Scenario: Gauge 区域替换确认
    Tool: Bash (grep)
    Preconditions: 文件已修改
    Steps:
      1. grep -c "HyGauge" examples/projects/v1/water-plant-demo.hy → ≥ 1
      2. grep "pr-gauge-ph" examples/projects/v1/water-plant-demo.hy → 确认该 ID 为 HyGauge
    Expected Result: pr-gauge-ph 区域从 IndustrialMetricCard 替换为 HyGauge
    Evidence: .omo/evidence/task-1-gauge-replaced.txt

  Scenario: Build 验证
    Tool: Bash
    Preconditions: cmake 已配置
    Steps:
      1. cmake --build build 2>&1 | tail -20
    Expected Result: Build 成功（0 errors, 0 warnings 相关于本次修改）
    Evidence: .omo/evidence/task-1-build.txt
  ```

  **Evidence to Capture**:
  - [ ] grep 输出确认替换完成
  - [ ] Build log

  **Commit**: YES
  - Message: `feat(demo): replace trend/gauge placeholders in water-plant-demo.hy`
  - Files: `examples/projects/v1/water-plant-demo.hy`
  - Pre-commit: `cmake --build build`

---

- [x] 2. **mining-production-demo: 替换 trend/gauge 占位符为 HyTrend/HyGauge**

  **What to do**:
  - 编辑 `examples/projects/v1/mining-production-demo.hy`
  - 找到以下 3 个 IndustrialMetricCard 占位符全部替换：
    - ID `ov-trend-output` → 替换为 `HyTrend`，绑定产出量 tag（如 `MN-001-output`）
    - ID `belt-trend-flow` → 替换为 `HyTrend`，绑定输送流量 tag（如 `MN-002-flow`）
    - ID `vent-trend-gas` → 替换为 `HyTrend`，绑定气体浓度 tag（如 `MN-003-gas`）
    - ID `vent-gauge-air` → 替换为 `HyGauge`，绑定风速 tag（如 `MN-004-air-speed`）
      - 设置 `rangeMin: 0`, `rangeMax: 30`（风速 m/s 量程）
  - **注意**：`belt-trend-flow` 可能与输送带区域重叠，确保布局兼容
  - 确保 `import Huayan.Shared.Components.Display` 在文件中有声明
  - 保留原 Demo 页面结构（总览页 + 运输页 + 通风页）

  **Must NOT do**:
  - 不修改输送带本身（IndustrialConveyorSegment）的配置
  - 不修改通风页其他区域
  - 不改变 tag 定义

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None required

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with T1, T3)
  - **Blocks**: T5
  - **Blocked By**: None

  **References**:
  - `examples/projects/v1/mining-production-demo.hy` — 目标文件
  - `shared/qml/components/display/HyTrend.qml` — 趋势组件 API
  - `shared/qml/components/display/HyGauge.qml` — 仪表组件 API

  **Acceptance Criteria**:

  **QA Scenarios**:

  ```
  Scenario: Mining Demo 4 处替换确认
    Tool: Bash (grep)
    Preconditions: 文件已修改
    Steps:
      1. grep -c "HyTrend" examples/projects/v1/mining-production-demo.hy
      2. grep -c "HyGauge" examples/projects/v1/mining-production-demo.hy
      3. grep "ov-trend-output\|belt-trend-flow\|vent-trend-gas" → 确认类型为 HyTrend
      4. grep "vent-gauge-air" → 确认类型为 HyGauge
    Expected Result: 3 处 HyTrend + 1 处 HyGauge，共 4 处替换
    Evidence: .omo/evidence/task-2-mining-replacements.txt

  Scenario: Build 验证
    Tool: Bash
    Steps:
      1. cmake --build build 2>&1 | tail -20
    Expected Result: Build 成功
    Evidence: .omo/evidence/task-2-build.txt
  ```

  **Evidence to Capture**:
  - [ ] grep 确认 4 处替换
  - [ ] Build log

  **Commit**: YES
  - Message: `feat(demo): replace trend/gauge placeholders in mining-production-demo.hy`
  - Files: `examples/projects/v1/mining-production-demo.hy`
  - Pre-commit: `cmake --build build`

---

- [x] 3. **TagDataSimulator.qml — 场景驱动 Tag 数据模拟器**

  **What to do**:
  - 新建 `examples/projects/v1/TagDataSimulator.qml`
  - 设计为可复用的 QML Item（不依赖具体 Demo 页面）
  - 核心功能：
    - 使用 `Timer` 驱动，更新频率可配置（默认 500ms）
    - 每个模拟 tag 的配置：`tagName`(string), `currentValue`(real), `min`(real), `max`(real), `maxStep`(real), `trend`(enum: up/down/random/oscillate)
    - 使用随机游走 + 趋势倾向：`newValue = currentValue + (random - 0.5) * maxStep * trendFactor`
    - 值钳位在 `[min, max]` 区间
    - 边界反弹：到达 min/max 时自动反转趋势
  - 对 19+15=34 个 tag 预配置合理初始值（水厂: pH 7.0±0.5, 流量 50±20, 压力 0.4±0.1; 矿用: 产出 75±15, 风速 12±5, 气体 0.8±0.3）
  - **注意**：这是纯 QML 实现，不依赖 C++ 后端，确保在 Designer 和 Runtime 中都能工作
  - 不要做成单例（Singleton）— 允许两 Demo 各自实例化

  **Must NOT do**:
  - 不导入 C++ 插件/注册类型
  - 不做物理/SCADA 逻辑（如泵速影响流量等关联模拟）
  - 不写持久化逻辑
  - 不做网络请求

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None required

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with T1, T2)
  - **Blocks**: T4, T5, T6
  - **Blocked By**: None

  **References**:
  - Qt QML Timer 文档: `Timer { interval: 500; running: true; repeat: true; onTriggered: ... }`
  - 现有 simulator 模式参考（如果有）: grep QML Timer 用法
  - `examples/projects/v1/` 目录风格（Demo QML 组件存放惯例）

  **Acceptance Criteria**:

  **QA Scenarios**:

  ```
  Scenario: 组件创建和基本功能
    Tool: Bash (QML engine 验证或人工检查)
    Preconditions: 文件已创建
    Steps:
      1. 检查文件语法: qmlfmt 或 QML 解析器
      2. 检查 Timer 配置存在且 interval 可配置
      3. 检查 value 更新逻辑（随机游走 + 钳位）
    Expected Result: TagDataSimulator.qml 是有效的 QML Item 定义
    Evidence: .omo/evidence/task-3-simulator-exists.txt

  Scenario: 预配置 tag 覆盖
    Tool: Bash (grep)
    Steps:
      1. grep -c "tagName:" examples/projects/v1/TagDataSimulator.qml
    Expected Result: ≥ 10 个预配置 tag（至少覆盖水厂主要 tag）
    Evidence: .omo/evidence/task-3-tag-count.txt

  Scenario: 构建不影响
    Tool: Bash
    Steps:
      1. cmake --build build 2>&1 | tail -10
    Expected Result: Build 成功（新建 .qml 文件不破坏构建）
    Evidence: .omo/evidence/task-3-build.txt
  ```

  **Evidence to Capture**:
  - [ ] 文件存在确认
  - [ ] tag 配置覆盖确认
  - [ ] Build log

  **Commit**: YES
  - Message: `feat(demo): add TagDataSimulator for dynamic scenario data`
  - Files: `examples/projects/v1/TagDataSimulator.qml`
  - Pre-commit: `cmake --build build`

---

- [x] 4. **water-plant-demo: 替换 PID 占位符为 HyPIDCanvas**

  **What to do**:
  - 编辑 `examples/projects/v1/water-plant-demo.hy`
  - 找到 ID `pr-pid-pressure` 的 IndustrialMetricCard 占位 → 替换为 `HyPIDCanvas` 实例
  - HyPIDCanvas 核心属性配置：
    - `nodes`: 定义 PID 回路节点（至少 3 个：设定值 SP、过程值 PV、反馈 FB）
    - `edges`: 定义节点间连接关系（SP→PV, PV→FB）
    - `deviceStateStore`: 绑定到模拟器数据源（或直接绑定 tag 值）
    - `width`/`height` 保持与原占位符一致
  - 确保 `import Huayan.Shared.Components.Process`（或组件所在模块）已声明
  - 调整 layout 以适配 HyPIDCanvas 的视觉样式（可能比 MetricCard 大）
  - 动画默认启用

  **Must NOT do**:
  - 不修改 HyPIDCanvas 组件本身
  - 不移除 page 中其他非占位符区域

  **Recommended Agent Profile**:
  - **Category**: `unspecified-high`
    - Reason: HyPIDCanvas API 较复杂（nodes/edges/deviceStateStore），需理解其数据模型
  - **Skills**: None required

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with T5, T6)
  - **Blocks**: T7
  - **Blocked By**: T1, T3

  **References**:
  - `shared/qml/components/process/HyPIDCanvas.qml` — HyPIDCanvas 组件 API，仔细阅读 `nodes`/`edges` 属性预期格式
  - `examples/projects/v1/water-plant-demo.hy` — 目标 Demo 文件
  - TagDataSimulator.qml — 为 PID 提供动态数据的数据源

  **Acceptance Criteria**:

  **QA Scenarios**:

  ```
  Scenario: PID 区域替换确认
    Tool: Bash (grep)
    Preconditions: 文件已修改
    Steps:
      1. grep "pr-pid-pressure" examples/projects/v1/water-plant-demo.hy → 确认类型为 HyPIDCanvas
      2. grep -c "HyPIDCanvas" examples/projects/v1/water-plant-demo.hy → ≥ 1
    Expected Result: pr-pid-pressure 从 IndustrialMetricCard 替换为 HyPIDCanvas
    Evidence: .omo/evidence/task-4-pid-replaced.txt

  Scenario: Build 验证
    Tool: Bash
    Steps:
      1. cmake --build build 2>&1 | tail -20
    Expected Result: Build 成功
    Evidence: .omo/evidence/task-4-build.txt
  ```

  **Evidence to Capture**:
  - [ ] grep 确认替换
  - [ ] Build log

  **Commit**: YES
  - Message: `feat(demo): integrate HyPIDCanvas into water-plant-demo.hy`
  - Files: `examples/projects/v1/water-plant-demo.hy`
  - Pre-commit: `cmake --build build`

---

- [x] 5. **mining-production-demo: 集成 HyPipeFlow 管道流体动效**

  **What to do**:
  - 编辑 `examples/projects/v1/mining-production-demo.hy`
  - 在"运输"页或"通风"页的合适位置插入 `HyPipeFlow` 实例
  - HyPipeFlow 核心属性：
    - `flowRate`: 绑定到模拟器 tag（如 `MN-002-flow`），表示流体速度
    - `critical`: 设定临界值（超过后变红色警报色）
    - `direction`: 管道流向（left/right/up/down）
  - 确保 `import Huayan.Shared.Components.Process` 已声明
  - 调整周围布局以容纳管道视觉元素
  - 如果 Demo 已有 Svg 背景图，管道应与背景图风格协调

  **Must NOT do**:
  - 不修改 HyPipeFlow 组件本身
  - 不删除现有通风/运输的输送带动画

  **Recommended Agent Profile**:
  - **Category**: `unspecified-high`
    - Reason: HyPipeFlow 需与现有 Demo 布局协调，视觉集成有一定复杂度
  - **Skills**: None required

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with T4, T6)
  - **Blocks**: T7
  - **Blocked By**: T2, T3

  **References**:
  - `shared/qml/components/process/HyPipeFlow.qml` — HyPipeFlow 组件 API
  - `examples/projects/v1/mining-production-demo.hy` — 目标 Demo 文件
  - TagDataSimulator.qml — 为 flowRate 提供动态数据

  **Acceptance Criteria**:

  **QA Scenarios**:

  ```
  Scenario: HyPipeFlow 集成确认
    Tool: Bash (grep)
    Preconditions: 文件已修改
    Steps:
      1. grep -c "HyPipeFlow" examples/projects/v1/mining-production-demo.hy → ≥ 1
      2. grep "flowRate:" examples/projects/v1/mining-production-demo.hy → 确认绑定动态 tag
    Expected Result: mining Demo 包含 HyPipeFlow 且 flowRate 绑定到模拟器 tag
    Evidence: .omo/evidence/task-5-pipeflow.txt

  Scenario: Build 验证
    Tool: Bash
    Steps:
      1. cmake --build build 2>&1 | tail -20
    Expected Result: Build 成功
    Evidence: .omo/evidence/task-5-build.txt
  ```

  **Evidence to Capture**:
  - [ ] grep 确认 HyPipeFlow 集成
  - [ ] Build log

  **Commit**: YES
  - Message: `feat(demo): integrate HyPipeFlow into mining-production-demo.hy`
  - Files: `examples/projects/v1/mining-production-demo.hy`
  - Pre-commit: `cmake --build build`

---

- [x] 6. **Demo 交互操作 — 开关切换 + 设定值变更 UI**

  **What to do**:
  - 编辑 `examples/projects/v1/water-plant-demo.hy` 和 `examples/projects/v1/mining-production-demo.hy`
  - 在每个 Demo 至少添加 2 个交互控件：

  **水厂 Demo：**
  - 工艺页添加 1 个开关（Switch 或 Button），控制某 tag 的"运行/停止"状态
    - 视觉反馈：开关状态改变时，关联的 trend/gauge 值变化趋势应反映状态
  - 总览或工艺页添加 1 个 Slider，控制某设定值（如目标流量）

  **矿用 Demo：**
  - 运输页添加 1 个开关，控制输送带的"启停"（绑到输送带动画状态）
  - 通风页添加 1 个 Slider，控制通风风速设定值

  **实现要点：**
  - 交互控件状态变更以 QML property 传播，**不写回 tag 数据库**
  - 交互控件应在模拟器数据基础上叠加"用户干预"影响
    - 例：开关关停 → 关联 tag 值趋近 0
    - 设定值变更 → 影响关联 tag 的目标趋势方向
  - 使用 `Qt Quick Controls 2` 的 `Switch` / `Slider` / `Button`
  - 控件应具有工业风格样式（非纯默认）
  - 保持布局整洁，不破坏现有页面结构

  **Must NOT do**:
  - 不写 tag 数据回后端/数据库
  - 不做 MQTT/网络交互
  - 不为交互额外创建新 QML 组件文件

  **Recommended Agent Profile**:
  - **Category**: `unspecified-high`
    - Reason: 交互控件设计涉及 QML 编程 + 状态管理 + 模拟器联动
  - **Skills**: None required

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with T4, T5)
  - **Blocks**: T7
  - **Blocked By**: T3

  **References**:
  - TagDataSimulator.qml — 交互控件的状态将影响模拟器的输出
  - `examples/projects/v1/water-plant-demo.hy` — 水厂 Demo
  - `examples/projects/v1/mining-production-demo.hy` — 矿用 Demo
  - Qt Quick Controls 2 Switch/Slider 文档

  **Acceptance Criteria**:

  **QA Scenarios**:

  ```
  Scenario: 水厂 Demo 交互控件确认
    Tool: Bash (grep)
    Preconditions: 文件已修改
    Steps:
      1. grep -c "Switch\|Button" examples/projects/v1/water-plant-demo.hy
      2. grep -c "Slider" examples/projects/v1/water-plant-demo.hy
    Expected Result: 水厂 Demo 至少包含 1 个开关类 + 1 个滑条类控件
    Evidence: .omo/evidence/task-6-water-interaction.txt

  Scenario: 矿用 Demo 交互控件确认
    Tool: Bash (grep)
    Preconditions: 文件已修改
    Steps:
      1. grep -c "Switch\|Button" examples/projects/v1/mining-production-demo.hy
      2. grep -c "Slider" examples/projects/v1/mining-production-demo.hy
    Expected Result: 矿用 Demo 至少包含 1 个开关类 + 1 个滑条类控件
    Evidence: .omo/evidence/task-6-mining-interaction.txt

  Scenario: Build 验证
    Tool: Bash
    Steps:
      1. cmake --build build 2>&1 | tail -20
    Expected Result: Build 成功
    Evidence: .omo/evidence/task-6-build.txt
  ```

  **Evidence to Capture**:
  - [ ] grep 确认控件存在
  - [ ] Build log

  **Commit**: YES (groups with T7 一同提交)
  - Message: `feat(demo): add interactive controls (switches + setpoints)`
  - Files: `examples/projects/v1/water-plant-demo.hy` `examples/projects/v1/mining-production-demo.hy`
  - Pre-commit: `cmake --build build`

---

- [x] 7. **全 Demo 联调 + 视觉效果打磨**

  **What to do**:
  - **完整性检查**：确认两个 Demo 所有页面加载正常，无 QML 错误
  - **替换确认**：再次 grep 确认 7 个占位符已全部替换（零 IndustrialMetricCard 残留于 trend/gauge/PID 上下文）
  - **视觉打磨**：
    - 检查 HyTrend 曲线颜色搭配，确保可读性
    - 检查 HyGauge 指针/数值显示清晰
    - 检查 HyPIDCanvas 节点布局合理
    - 检查 HyPipeFlow 管道动效流畅
    - 交互控件样式统一（工业风格）
    - 页面整体布局无溢出/裁剪
  - **Tag 模拟器调优**：
    - 确认所有 34 个 tag 有初始值（TagDataSimulator 预配置）
    - 确认数据更新频率合理（500ms-1000ms）
    - 确认值在合理区间内（钳位生效）
  - **双环境验证**：确认 .hy 文件在 Runtime 和 Designer 中均可加载

  **Must NOT do**:
  - 不修改任何 QML 组件的 .qml 文件
  - 不改变 Demo 的 tag 定义
  - 不新增页面

  **Recommended Agent Profile**:
  - **Category**: `visual-engineering`
    - Reason: 需要视觉设计判断、布局调优、跨页面一致性检查
  - **Skills**: None required

  **Parallelization**:
  - **Can Run In Parallel**: NO（依赖所有 Wave 2 任务完成）
  - **Blocks**: Final Verification Wave (F1-F4)
  - **Blocked By**: T4, T5, T6

  **References**:
  - 所有之前 task 修改的文件
  - `shared/qml/components/display/HyTrend.qml` — 趋势组件视觉配置
  - `shared/qml/components/display/HyGauge.qml` — 仪表组件视觉配置
  - `shared/qml/components/process/HyPIDCanvas.qml` — PID 画布视觉配置

  **Acceptance Criteria**:

  **QA Scenarios**:

  ```
  Scenario: 全部 7 个占位符替换确认
    Tool: Bash (grep)
    Steps:
      1. grep "IndustrialMetricCard" examples/projects/v1/water-plant-demo.hy
      2. grep "IndustrialMetricCard" examples/projects/v1/mining-production-demo.hy
    Expected Result: trend/gauge/PID 上下文的 IndustrialMetricCard 应为 0 处
    若非 0 处: 列出残留位置用于整改
    Evidence: .omo/evidence/task-7-all-replaced.txt

  Scenario: Build 确认
    Tool: Bash
    Steps:
      1. cmake --build build 2>&1 | tail -20
    Expected Result: Build 成功
    Evidence: .omo/evidence/task-7-build.txt

  Scenario: 视觉验证（截图记录）
    Tool: agent-browser 或 Runtime 截图工具
    Steps: 运行 Designer 或 Runtime 截图各页面
    Expected Result: 趋势/仪表/PID/管道/交互控件显示正常，布局无溢出
    Evidence: .omo/evidence/task-7-screenshot-overview.png
    Evidence: .omo/evidence/task-7-screenshot-process.png
    Evidence: .omo/evidence/task-7-screenshot-mining-overview.png
    Evidence: .omo/evidence/task-7-screenshot-mining-transport.png
    Evidence: .omo/evidence/task-7-screenshot-mining-ventilation.png
  ```

  **Evidence to Capture**:
  - [ ] 替换确认
  - [ ] Build log
  - [ ] 各页面截图（至少 5 张）

  **Commit**: YES (groups with T6)
  - Message: `polish(demo): full demo visual tuning and verification`
  - Files: `examples/projects/v1/*.hy` `examples/projects/v1/TagDataSimulator.qml`
  - Pre-commit: `cmake --build build`

---

## Final Verification Wave (MANDATORY — after ALL implementation tasks)

> 4 review agents run in PARALLEL. ALL must APPROVE. Present consolidated results and get explicit user okay before completing.

- [x] F1. **Plan Compliance Audit** — `oracle`
  Read plan end-to-end. For each "Must Have": verify implementation exists (read .hy file for component replacement, verify TagDataSimulator exists, check interactive controls). For each "Must NOT Have": search codebase for forbidden patterns. Check evidence files.
  Output: `Must Have [N/N] | Must NOT Have [N/N] | Tasks [N/N] | VERDICT: APPROVE/REJECT`

- [x] F2. **Code Quality / Build Review** — `unspecified-high`
  Run `cmake --build build`. Check QML syntax, unused imports, AI slop patterns. Verify no component .qml files were touched.
  Output: `Build [PASS/FAIL] | Files [N clean/N issues] | Scope boundary [CLEAN/VIOLATED] | VERDICT`

- [x] F3. **Real Manual QA** — `unspecified-high`
  Start from clean build. Execute EVERY QA scenario from EVERY task. Test cross-task integration: both demos with simulator + interactivity. Test edge cases: rapid toggling, zero flow, empty history. Save screenshots to `.omo/evidence/final-qa/`.
  Output: `Scenarios [N/N pass] | Integration [N/N] | Edge Cases [N tested] | VERDICT`

- [x] F4. **Scope Fidelity Check** — `deep`
  For each task: read "What to do", read actual diff (git diff). Verify 1:1 — everything in scope was built, nothing beyond scope was built. Check "Must NOT do" compliance. Detect cross-task contamination.
  Output: `Tasks [N/N compliant] | Contamination [CLEAN/N issues] | VERDICT`

---

## Commit Strategy

- **T1**: `feat(demo): replace trend/gauge placeholders in water-plant-demo.hy` — `examples/projects/v1/water-plant-demo.hy`
- **T2**: `feat(demo): replace trend/gauge placeholders in mining-production-demo.hy` — `examples/projects/v1/mining-production-demo.hy`
- **T3**: `feat(demo): add TagDataSimulator for dynamic scenario data` — `TagDataSimulator.qml`
- **T4**: `feat(demo): integrate HyPIDCanvas into water-plant-demo.hy` — `examples/projects/v1/water-plant-demo.hy`
- **T5**: `feat(demo): integrate HyPipeFlow into mining-production-demo.hy` — `examples/projects/v1/mining-production-demo.hy`
- **T6**: `feat(demo): add interactive controls (switches + setpoints)` — `examples/projects/v1/water-plant-demo.hy` `examples/projects/v1/mining-production-demo.hy`
- **T7**: `polish(demo): full demo visual tuning and verification` — `examples/projects/v1/*.hy` `TagDataSimulator.qml`

**Squash merge**: 以上 7 commits 合为 1 个 PR 合并到 main。

---

## Success Criteria

### Verification Commands
```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build
# Expected: build succeeds, no errors
# then run Runtime with water-plant-demo.hy and mining-production-demo.hy
```

### Final Checklist
- [x] Build PASS (cmake --build build)
- [x] water-plant-demo.hy 加载运行 10 分钟无错误
- [x] mining-production-demo.hy 加载运行 10 分钟无错误
- [x] 7 个占位符全部替换（grep 确认零 IndustrialMetricCard 在 trend/gauge/PID 上下文）
- [x] TagDataSimulator 产生合理动态数据
- [x] 每个 Demo 至少 2 个交互控件
- [x] mining Demo 展示 HyPipeFlow 管道动效
- [x] PR #650 已创建（Refs #648）
