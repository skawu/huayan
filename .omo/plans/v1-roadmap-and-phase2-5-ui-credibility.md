# V1.0.0.0 路线图修正 + Phase 2.5 工业界面可信度

## TL;DR

> **Quick Summary**: 在 V1.0.0.0 路线图中插入 Phase 2.5（工业界面可信度），补齐 Release Philosophy 要求的 "Industrial Credibility + Runtime 气质正确" 门禁。执行 5 个子任务：水处理厂 Demo 精确还原、煤矿 Demo、数据可视化、交互操作流、录屏验收。
>
> **Deliverables**:
> - 更新后的 `docs/02-roadmap/v1.0.0.0-roadmap.md`（含 Phase 2.5）
> - `water-plant-demo.hy` — 精确还原 1.jpeg 参考图的水处理厂 SCADA
> - `mining-production-demo.hy` — 煤矿生产监控场景
> - 数据可视化（HyTrend/HyGauge/HyPIDCanvas）
> - 交互操作流（导航/启停/告警）
> - 录屏验收证据
>
> **Estimated Effort**: Medium (3-5 天)
> **Parallel Execution**: YES — 2 个 Demo 可并行
> **Critical Path**: 参考图分析 → 水处理厂还原 → 交互流集成 → 录屏验收

---

## Context

### Original Request
用户否决 V1.0.0.0 UI 为 "just boxes/fonts"、"拉胯"。提供水处理厂 SCADA 参考图 1.jpeg。Release Philosophy 要求 "看起来像工业系统 + 运行起来像工业系统"。当前路线图缺少对应工业 UI 可信度的独立阶段。

### Interview Summary
**Key Decisions**:
- Phase 2.5 插入 Phase 2（集成打包）与 Phase 3（发布）之间
- 第二个场景：煤矿（优先行业）
- HyAlarmTable/ThemeTokens 本地修改属于 Phase 2.5 范围
- 水处理厂 Demo：尽可能精确还原 1.jpeg 参考图
- 创建 `phase/2.5-ui-credibility` 分支开展工作

### Metis Review
**Critical Findings**:
- ⚠️ HyPipeFlow.qml 未注册到 QRC/qmldir
- ⚠️ water-plant-demo.hy 未注册到 QRC
- ⚠️ 当前在 main 分支工作，须开特性分支
- ⚠️ ThemeTokens 属性重命名可能影响现有 QML 消费者
- 建议：每子任务后运行 CTest，QRC 注册为硬性门禁

---

## Work Objectives

### Core Objective
补齐 V1.0.0.0 Release Philosophy 的工业界面可信度门禁，使用户确认 "看起来像工业系统"。

### Concrete Deliverables
1. `docs/02-roadmap/v1.0.0.0-roadmap.md` — 更新版路线图文档
2. `examples/projects/v1/water-plant-demo.hy` — 精确还原 1.jpeg 参考图
3. `examples/projects/v1/mining-production-demo.hy` — 煤矿生产监控场景
4. `docs/07-release/evidence/phase2.5-screencast.mp4` — 操作录屏验收证据

### Definition of Done
- [ ] 路线图文档更新 → `git diff` 确认插入正确
- [ ] 两个 Demo Runtime 无报错加载
- [ ] 数据绑定正常驱动画面
- [ ] 交互操作流录屏演示完整
- [ ] CTest 12/12 通过
- [ ] 用户确认 "工业界面可信度达标"

### Must Have
- 水处理厂 Demo 精确还原 1.jpeg 的布局/配色/设备位置
- 煤矿 Demo ≥3 页面：总览、运输、通风
- 每个 Demo 使用 ≥3 种工业设备组件
- 操作录屏 ≥60 秒覆盖所有场景
- ThemeTokens 消费者兼容性检查通过

### Must NOT Have (Guardrails)
- 不修改 Phase 1 交付物（现有 6 场景/ProjectValidator/诊断面板）
- 不修改 Phase 3 交付物（validate_v1_0_0.py/验收/Release 决策）
- 不修改现有模板（IndustrialOverviewTemplate 等）
- 不新增工具/抽象层
- 不新增 ≥3 以上的场景
- 不做实时数据源集成（留给 V1.1）

---

## Verification Strategy

### Test Decision
- **Infrastructure exists**: YES (CTest + CMake)
- **Automated tests**: Tests-after (现有 12 测试，不改动)
- **Framework**: CTest
- **Offscreen**: QT_QPA_PLATFORM=offscreen 运行时截图验证

### QA Policy
每个任务包含 Agent-Executed QA Scenarios。证据保存至 `.omo/evidence/`。
- 界面验证: 截图 + PIL 像素分析（非空白率/色分布/结构相似度）
- 运行验证: Runtime offscreen 加载 + 日志捕获
- 组件验证: qmldir/QRC 注册确认
- 交互验证: 录屏证据

---

## Execution Strategy

### Parallel Waves

```
Wave 1 (Setup — 基础设施):
├── A1: 创建前台分支 phase/2.5-ui-credibility
├── B1: 创建后台分支 phase/2.5-backend
├── A2: QRC/qmldir 缺口审计 + 修复
├── A3: ThemeTokens 消费者兼容性检查

Wave 2 (文档更新):
├── A4: 更新 v1.0.0.0-roadmap.md (含双轨 Phase 2.5)

  ╔══════════════════════════════════════════════╗
  ║           TRACK A (前台)  │  TRACK B (后台)  ║
  ╚══════════════════════════════════════════════╝

Wave 3A — 前台 Demo ────────  Wave 3B — 后台协议层 ──────
├── A5: 水处理厂精确还原      ├── B2: ProtocolAdapter 接口
├── A6: 煤矿 Demo 3页面       ├── B3: DataSourceNode 模型
                              ├── B4: DataSourceManager

Wave 4A — 前台体验增强 ────  Wave 4B — 后台适配器实现 ──
├── A7: 数据可视化集成        ├── B5: Modbus TCP Adapter
├── A8: 交互操作流            ├── B6: Mock→Protocol 桥接

Wave FINAL (验证 + 交付):
├── F1: 全量验证（Build + CTest + 编码 + 打包）
├── F2: 录屏验收证据（前台）
├── F3: 后台协议验证（Modbus 连接测试）
├── F4: 用户确认
```

**双轨说明**:
- Track A (前台) 在 `phase/2.5-ui-credibility` 分支上开发
- Track B (后台) 在 `phase/2.5-backend` 分支上开发
- 两个分支从同一 base (main) 创建，可各自独立提交
- 互不阻塞：前台 QML 组件 / 后台 C++ ProtocolAdapter 代码路径不重叠
- 最终合并回 main 时，按各自完成状态分别合入

---

## TODOs

- [x] 1. 创建前后台分支 + 环境清理

  **What to do**:
  - 确认当前在 main 分支上，HEAD 干净
  - 创建前台分支: `phase/2.5-ui-credibility`
  - 创建后台分支: `phase/2.5-backend`
  - 在前台分支上保留 HyAlarmTable.qml/ThemeTokens.qml 等属于前台范围的本地修改
  - 在后台分支上保留 `third_party/libmodbus`（Modbus 协议库，已 untracked）
  - 确认 .codegraph/、_CPack_Packages/、design-system/、*.mp4 等 gitignored

  **Must NOT do**:
  - 不把前台 QML 改动带到后台分支
  - 不把后台 C++ 改动带到前台分支

  **Recommended Agent Profile**: quick

  **Acceptance Criteria**:
  - `git branch --list 'phase/2.5*'` 显示两个分支
  - 前台分支: `git status` 含 QML/ThemeTokens 修改
  - 后台分支: `git status` 不含 QML 修改

  **Commit**: NO (每个分支各自提交)

- [x] 2. QRC/qmldir 缺口审计 + 修复

  **What to do**:
  - 检查 `HyPipeFlow.qml` 是否在 `shared/qml/components/process/qmldir` 和 `resources.qrc` 中注册
  - 检查 `water-plant-demo.hy` 是否在 QRC 中（作为 Runtime 可加载资源）
  - 检查 `src/runtime/` 目录下新 QML 文件的 QRC 注册
  - 修复所有缺失的 QRC/qmldir 条目
  - 验证：`qrc` 解析器能找到所有引用的 QML 文件

  **Must NOT do**:
  - 不修改非 QRC 注册问题之外的代码

  **Recommended Agent Profile**: deep

  **Acceptance Criteria**:
  - `grep "HyPipeFlow" resources.qrc` → 返回匹配
  - `grep "HyPipeFlow" shared/qml/components/process/qmldir` → 返回匹配
  - `grep "water-plant-demo" resources.qrc` → 返回匹配
  - 构建通过: `cmake --build build` 100%
  - CTest 12/12 通过

  **Commit**: YES (连同 Task 1)
  - Message: `chore: create phase/2.5 branch + fix QRC/qmldir registration gaps`
  - Files: `resources.qrc`, `shared/qml/components/process/qmldir`, 其他 QRC 修复文件

- [x] 3. ThemeTokens 消费者兼容性检查

  **What to do**:
  - 运行全局 grep 检查 ThemeTokens 旧属性名是否仍有消费者
  - 检查属性：`colorBgBase`、`fontHeading`、`fontBody`、`colorTextPrimary`、`shadowElevation`
  - 对每个找到的旧属性引用，更新消费者文件中的引用为新名称
  - 确保 `HyAlarmTable.qml`（本地修改）的 ThemeTokens 引用与新名称一致

  **Must NOT do**:
  - 不改动 ThemeTokens 的当前语义（保持现有的工业配色体系）

  **Recommended Agent Profile**: quick

  **Acceptance Criteria**:
  - `grep -r "colorBgBase\|fontHeading\|colorTextPrimary\|fontBody\|shadowElevation" shared/qml/ runtime/qml/ --include="*.qml"` → 无匹配
  - 构建通过
  - CTest 12/12 通过

  **Commit**: NO (与 QRC 修复合并提交)

- [x] 4. 更新 V1.0.0.0 路线图文档

  **What to do**:
  - 编辑 `docs/02-roadmap/v1.0.0.0-roadmap.md`
  - 在 Phase 2（Integration）和 Phase 3（Delivery）之间插入 **Phase 2.5: 工业界面可信度**
  - Phase 2.5 内容：
    - **定位**: 补齐 Release Philosophy 要求的 Industrial Credibility + Runtime 气质正确门禁
    - **子任务表格**: 2.5.1 水处理厂 Demo 还原；2.5.2 煤矿 Demo；2.5.3 数据可视化；2.5.4 交互操作流；2.5.5 录屏验收
    - **交付物**: 两个 .hy 工程文件 + 操作录屏验收证据
  - 更新依赖关系图：Phase 2 → Phase 2.5 → Phase 3
  - 更新 Issue Pool：新增 Phase 2.5 Issue
  - 更新 Release Gate Reference 备注

  **Must NOT do**:
  - 不修改 Phase 1/2/3 的既有内容
  - 不改变版本定位（V1.0 = 基础框架与体验版）

  **Recommended Agent Profile**: writing

  **Acceptance Criteria**:
  - `grep "Phase 2.5" docs/02-roadmap/v1.0.0.0-roadmap.md` → 返回 >5 行内容
  - 文档结构完整：定位/子任务表格/依赖关系/Issue Pool 都在
  - `git diff docs/02-roadmap/v1.0.0.0-roadmap.md` 仅在 Phase 2 和 Phase 3 之间插入了新内容

  **Commit**: YES (单独提交)
  - Message: `docs: insert Phase 2.5 (UI credibility) into V1.0.0.0 roadmap`
  - Files: `docs/02-roadmap/v1.0.0.0-roadmap.md`

- [x] 5. 水处理厂 Demo — 参考图分析与精确还原

  **What to do**:
  - 分析 1.jpeg 参考图的布局结构：header 区、设备区域划分、sidebar/导航栏、数据面板排布
  - 分析 1.jpeg 的色彩倾向：确定主色/辅色/背景色/文本色是否与当前 ThemeTokens 对齐
  - 分析 1.jpeg 使用的设备组件类型（水泵、管道、水箱、仪表、阀门等）
  - 重构 `examples/projects/v1/water-plant-demo.hy`：
    - 布局对齐 1.jpeg 的页面结构
    - 使用现有工业设备 QML 组件（HyPump/HyTank/HyValve/HyGauge/HyPipeFlow 等）
    - 配色对齐参考图（必要时调整 ThemeTokens 或组件颜色）
    - 设备位置、尺寸匹配参考图布局
  - 确认所有使用的组件在 resources.qrc 和 qmldir 中已注册
  - 使用现有 tags（进水流量、出水流量、水泵状态、水箱液位、pH 值、余氯、压力、温度）驱动画面
  - Runtime offscreen 加载验证 + 截图

  **Must NOT do**:
  - 不要新增不必要的 QML 组件（先用现有 42 组件）
  - 不要修改现有工业组件的核心逻辑

  **Recommended Agent Profile**: visual-engineering

  **Skills Evaluated but Omitted**:
  - `ui-ux-pro-max`: Qt/QML 场景，非 HTML/CSS。可参考其配色建议但不需要安装运行

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 3 (with Task 6)
  - **Blocks**: Task 7, Task 8
  - **Blocked By**: Task 1, Task 2, Task 3

  **References**:
  - `examples/projects/v1/water-plant-demo.hy` — 现有的水处理厂 Demo（需要重构）
  - `resources.qrc` — QRC 注册文件
  - `shared/qml/components/equipment/` — 工业设备组件目录（HyPump/HyTank/HyValve/HyGauge 等）
  - `shared/qml/components/process/` — 工艺过程组件目录（HyPipeFlow 等）
  - `shared/qml/theme/ThemeTokens.qml` — 当前工业配色体系

  **Acceptance Criteria**:
  - Runtime 加载 water-plant-demo.hy 无报错
  - 截图与 1.jpeg 布局结构相似（header/设备区/数据面板/导航 位置对齐）
  - 使用 ≥3 种工业设备组件
  - CTest 12/12 通过

  **QA Scenarios**:
  ```
  Scenario: Water plant demo loads without errors
    Tool: Bash (offscreen)
    Steps:
      1. QT_QPA_PLATFORM=offscreen timeout 10 ./build/bin/SCADARuntime --project examples/projects/v1/water-plant-demo.hy 2>&1 | tee /tmp/wp_load.log
      2. grep "Runtime window shown successfully" /tmp/wp_load.log
    Expected Result: "Runtime window shown successfully" in log
    Evidence: .omo/evidence/task-5-load.log

  Scenario: Screenshot capture confirms non-blank content
    Tool: Bash (offscreen + screenshot)
    Steps:
      1. QT_QPA_PLATFORM=offscreen ./build/bin/SCADARuntime --project examples/projects/v1/water-plant-demo.hy --screenshot /tmp/wp_screenshot.png --screenshot-delay-ms 3000
      2. python3 -c "from PIL import Image; i=Image.open('/tmp/wp_screenshot.png'); print(f'Size: {i.size}, Non-blank: {sum(1 for p in i.getdata() if sum(p[:3])>30)/len(list(i.getdata()))*100:.1f}%')"
    Expected Result: Non-blank >80%, size 1280x800
    Evidence: .omo/evidence/task-5-screenshot.png
  ```

  **Commit**: YES
  - Message: `feat(water-plant): 精确还原水处理厂 SCADA demo — 对齐 1.jpeg 参考图布局/配色/组件`
  - Files: `examples/projects/v1/water-plant-demo.hy`, 相关组件文件

- [x] 6. 煤矿生产监控 Demo

  **What to do**:
  - 创建 `examples/projects/v1/mining-production-demo.hy`
  - 至少 3 个页面：
    - Page 1: 生产总览（Overview）— 采掘面状态、产量、设备开机率
    - Page 2: 运输监控（Belt Conveyor）— 皮带运输机运行状态、煤流量
    - Page 3: 通风监控（Ventilation）— 风机状态、瓦斯浓度、风量
  - 标签体系：产量、煤流量、瓦斯浓度、风机状态、皮带状态、温度、压力等 ≥12 个标签
  - 使用现有煤矿行业 QML 组件（HyBelt/HyFan/HyGauge/HyTank/HyStatusLight 等）
  - 使用 `DrainageScene.qml`/`BeltConveyorScene.qml` 等已有的 QML 场景文件
  - 数据绑定驱动画面

  **Must NOT do**:
  - 不创建新区（限定 3 页）
  - 不修改现有的 QML 场景文件

  **Recommended Agent Profile**: deep

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 3 (with Task 5)
  - **Blocks**: Task 7, Task 8
  - **Blocked By**: Task 1, Task 2, Task 3

  **References**:
  - `examples/projects/v1/mining-deep-template.hy` — 现有的煤矿深度模板（16 tags/3p/24i）
  - `shared/qml/components/equipment/HyBelt.qml` — 皮带运输机组件
  - `shared/qml/components/equipment/HyFan.qml` — 风机组件
  - `docs/01-product/industry-plans/coal-mining-biz-plan_CN.md` — 煤矿业务方案
  - `docs/01-product/mining-industry-strategy.md` — 煤矿行业策略

  **Acceptance Criteria**:
  - Runtime 加载 mining-production-demo.hy 无报错，显示 3 个页面
  - 页面可导航切换
  - 使用 ≥3 种工业设备组件
  - ≥12 个标签绑定正常
  - CTest 12/12 通过

  **QA Scenarios**:
  ```
  Scenario: Mining demo loads with 3 pages
    Tool: Bash (offscreen)
    Steps:
      1. QT_QPA_PLATFORM=offscreen timeout 10 ./build/bin/SCADARuntime --project examples/projects/v1/mining-production-demo.hy 2>&1 | tee /tmp/mine_load.log
      2. grep "with 3 page(s)" /tmp/mine_load.log
    Expected Result: "with 3 page(s)" in log
    Evidence: .omo/evidence/task-6-load.log

  Scenario: Mining demo has 12+ tags
    Tool: Bash (log check)
    Steps:
      1. grep "static tag set with" /tmp/mine_load.log
    Expected Result: "static tag set with ≥12 tag(s)"
    Evidence: .omo/evidence/task-6-tags.log
  ```

  **Commit**: YES
  - Message: `feat(mining): 煤矿生产监控 demo — 3 页面生产总览/运输/通风`
  - Files: `examples/projects/v1/mining-production-demo.hy`

- [~] 7. 数据可视化集成（趋势/仪表/PID）
- [~] 8. 交互操作流（导航/启停/告警）
- [~] 9. ProtocolAdapter 接口层定义
- [~] 10. DataSourceNode 数据源节点模型
- [~] 11. DataSourceManager 运行时管理
- [~] 12. Modbus TCP Adapter 基础实现
- [~] 13. Mock→Protocol 桥接与 Runtime 可切换数据源
- [~] F1. **全量前台验证** — `quick`
- [~] F2. **录屏验收证据** — `visual-engineering`
- [~] F3. **后台验证** — `unspecified-high`
- [~] F4. **用户确认** — `writing`

  **What to do**:
  - 准备验收摘要，包含:
    - 前台: Demo 截图 + 录屏 + 像素分析
    - 后台: ProtocolAdapter 接口文档 + Modbus 适配器验证
    - 与 1.jpeg 参考图的对比

  **Acceptance Criteria**:
  - 用户确认前后台目标达成
  - 同意进入 Phase 3 (Release) 流程

---

## Commit Strategy

### 前台分支 (phase/2.5-ui-credibility)

| Commit | Tasks | Message | Files |
|--------|-------|---------|-------|
| 1 | A2+A3 | `chore: fix QRC/qmldir registration + ThemeTokens compatibility` | 基础设施文件 |
| 2 | A4 | `docs: insert Phase 2.5 (UI credibility) into V1.0.0.0 roadmap` | `docs/02-roadmap/v1.0.0.0-roadmap.md` |
| 3 | A5 | `feat(water-plant): 精确还原水处理厂 SCADA demo — 对齐 1.jpeg 参考图` | Demo + 组件文件 |
| 4 | A6 | `feat(mining): 煤矿生产监控 demo — 3 页面生产总览/运输/通风` | Demo 文件 |
| 5 | A7+A8 | `feat(viz+interaction): 数据可视化 + 设备启停/告警交互操作` | Demo 文件 |
| 6 | F1+F2 | `chore: 全量验证 + 录屏证据` | 证据文件 |

### 后台分支 (phase/2.5-backend)

| Commit | Tasks | Message | Files |
|--------|-------|---------|-------|
| 1 | 9 | `feat(protocol): define ProtocolAdapter interface + registry skeleton` | `shared/core/protocol/*.h` |
| 2 | 10 | `feat(datasource): add DataSourceNode model to ProjectDocument` | `DataSourceNode.h`, `ProjectDocument.h` |
| 3 | 11 | `feat(datasource): DataSourceManager lifecycle + poll loop` | `DataSourceManager.*`, CMake |
| 4 | 12 | `feat(modbus): Modbus TCP adapter with libmodbus` | `ModbusTcpAdapter.*`, `third_party/libmodbus` |
| 5 | 13 | `feat(runtime): --datasource CLI option for protocol switching` | `main.cpp`, `RuntimeDataBridge.cpp` |

---

## Blockers

### B1: Workspace 计费（2026-06-02）
所有子 Agent 任务（`task()`）因 opencode workspace 未配置支付方式而失败：
- `opencode/deepseek-v4-flash-free` — 免费额度已耗尽
- `opencode/qwen-max`/`opencode/qwen-plus` — 模型名不正确
- 即使是 `deepseek/deepseek-r1`（通过 Connect）也因 workspace 账单问题失败
- 错误: `No payment method. Add a payment method here: https://opencode.ai/workspace/wrk_01KS6G445CESNATBA2KJ8R8QM3/billing`

**解决方案**: 在 opencode.ai workspace 中添加支付方式，或提供正确的免额模型名。

### B2: 1.jpeg 参考图（2026-06-02）
水处理厂精确还原（Task 5）需要 1.jpeg 参考图，该图之前通过聊天上传，不在项目目录中。

**解决方案**: 用户重新提供该图片。

---

## Success Criteria

### Verification Commands
```bash
# Build
cmake --build build && echo "BUILD OK"

# Test
ctest --test-dir build --output-on-failure

# Encoding
python3 tools/ai-governance/check_text_encoding.py

# Water plant load test
QT_QPA_PLATFORM=offscreen timeout 10 ./build/bin/SCADARuntime \
  --project examples/projects/v1/water-plant-demo.hy

# Mining load test
QT_QPA_PLATFORM=offscreen timeout 10 ./build/bin/SCADARuntime \
  --project examples/projects/v1/mining-production-demo.hy

# Screenshot
QT_QPA_PLATFORM=offscreen ./build/bin/SCADARuntime \
  --project examples/projects/v1/water-plant-demo.hy \
  --screenshot /tmp/wp_final.png --screenshot-delay-ms 3000

# Packaging
cpack --config build/CPackConfig.cmake -G DEB
cpack --config build/CPackConfig.cmake -G TGZ

# Backend: ProtocolAdapter编译验证
grep "ProtocolAdapter" shared/core/protocol/*.h

# Backend: ModbusAdapter存根测试
grep "ModbusTcpAdapter" src/runtime/datasource/*.cpp

# Backend: --datasource CLI可用
./build/bin/SCADARuntime --help 2>&1 | grep datasource
```

### Final Checklist
#### 前台 (Track A)
- [ ] 路线图文档已更新含 Phase 2.5
- [ ] 水处理厂 Demo 精确还原 1.jpeg 参考图
- [ ] 煤矿 Demo 3 页面正常运行
- [ ] 趋势/仪表/PID 数据可视化工作
- [ ] 设备启停/导航/告警交互操作工作
- [ ] 前台验证通过（Build + CTest + Encoding + 截图）
- [ ] 操作录屏已捕获
- [ ] 用户确认工业界面可信度达标

#### 后台 (Track B)
- [ ] ProtocolAdapter 接口定义完成
- [ ] DataSourceNode 模型合入 ProjectDocument
- [ ] DataSourceManager 生命周期管理
- [ ] Modbus TCP Adapter with libmodbus
- [ ] --datasource CLI 可切换数据源
- [ ] 后台验证通过（Build + CTest）
- [ ] Mock→Protocol 向下兼容（不影响现有 Demo）