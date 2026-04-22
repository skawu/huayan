# 华颜 V1 仓库结构地图

## 1. 当前正式路径

- `designer/src/`：Designer C++ 入口与桥接控制器。
- `designer/qml/app/`：Designer 正式活跃 QML root。
- `designer/qml/components/`：Designer 活跃组件与面板区块。
  - `DesignerHeaderToolBar.qml`：标题栏工具栏（PR-BM 从 DesignerShell 拆出）
  - `DesignerStatusBar.qml`：状态栏（PR-BM 从 DesignerShell 拆出）
  - `DesignerSideNavPanel.qml`：左侧导航栏（PR-BM 从 DesignerShell 拆出）
  - `DesignerInspectorPanel.qml`：右侧检查器面板（PR-BO 从 DesignerShell 拆出）
  - `DesignerLeftPanel.qml`：左侧面板（PR-BP 从 DesignerShell 拆出）
  - `DesignerTemplateEntryPanel.qml`：模板入口面板
  - `DesignerBindingsActionsPanel.qml`：绑定/动作面板
  - `DesignerBottomPanel.qml`：底部面板
  - `DesignerCanvasToolbar.qml`：画布工具栏
  - `DesignerInfoCard.qml`：信息卡片
  - `DesignerPresetStatusCards.qml`：预设状态卡片
- `runtime/src/`：Runtime C++ 入口。
- `runtime/qml/app/`：Runtime 正式活跃 QML root 与场景分发辅助。
- `runtime/qml/components/`：Runtime 正式活跃组件目录。
  - `base/`：基础组件（HyPanelContainer, HyInfoCard 等），含 qmldir
  - `phase2/`：Phase 2 组件（HySectionHeader 等），含 qmldir
  - `overview/`：概览页面组件，含 qmldir
  - `video/`：视频页面组件，含 qmldir
  - `legacy/`：**PR-BO 大幅扩充**，从 runtime/components/ 迁移的组件，含 qmldir 模块定义
    - IndustrialPanelSurface, IndustrialPageHeader, IndustrialStatusCard（之前已迁）
    - IndustrialStatusLight, IndustrialConveyorSegment, IndustrialEquipmentBlock（PR-BM 新迁）
    - IndustrialFlowConnector, IndustrialSiloUnit, IndustrialRegionPanel（PR-BM 新迁）
    - IndustrialVideoTile, IndustrialAlarmTable, IndustrialEventList（PR-BM 新迁）
    - IndustrialSideStatusPanel（PR-BM 新迁）
    - IndustrialMetricCard, IndustrialSummaryStrip, IndustrialTrendPanel（PR-BO 新迁）
    - IndustrialVideoP0JointBand（PR-BO 新迁，PR-BP 迁移到 video 目录）
- `runtime/qml/theme/`：Runtime 令牌入口。
- `shared/`：Designer / Runtime 共用核心代码、元数据、共享令牌、公共资源。
- `examples/projects/regression/`：正式回归样例。
- `examples/projects/v1/`：**正式 V1 交付样例目录**，PR-BO 已实质提升为正式交付样例。
- `tools/product/`：本地构建、产品流水线、package 入口。
- `tools/validation/`：smoke、regression、encoding check。
- `build/`：**顶层构建目录**，唯一允许的构建目录，禁止任何子构建目录。

## 2. 兼容保留路径（只减不增）

- `src/DesignerShell.qml`：Designer 兼容壳，仍承载历史实现，但不再视为正式活跃 root。PR-BO 已拆出 DesignerInspectorPanel，壳继续变薄。
- `runtime/RuntimeShell.qml`：Runtime 兼容壳，仍保留入口兼容价值。

## 3. 待退役路径（legacy only，DEPRECATED）

### runtime/components/ - DEPRECATED，只减不增

**重要约束**：`runtime/components/` 目录从 PR-BL 起正式标记为 DEPRECATED，**只减不增**。

- 不再向此目录新增任何活跃组件。
- 残留组件按活跃度逐步迁移到 `runtime/qml/components/legacy/` 或对应的功能子目录。
- PR-BO 已迁移 4 个组件到 `runtime/qml/components/legacy/`，累计迁移 17 个组件。
- 残留组件：无（已全部迁移）

### src/ - 持续压缩

- `src/` 下历史 QML / 旧结构继续压缩，逐步归入 `designer/qml/` 正式路径。

## 4. PR-BO 真实迁移

### 4.1 顶层 build/ 规则强制落地

1. **所有脚本只使用顶层 build/**：`Invoke-LocalBuild.ps1`, `Invoke-ProductPipeline.ps1` 默认值改为 `build/`
2. **验证脚本更新**：`Invoke-DesignerSmoke.ps1`, `Invoke-RuntimeSmoke.ps1`, `Invoke-MvpRegression.ps1` 默认值改为 `build/install`
3. **文档更新**：`v1-build-run-package-guide.md` 示例全部改为只使用 `build/`
4. **禁止子构建目录**：不允许再创建 `build/pr-*`、`build/*-pipeline`、`build/product-*` 等子目录

### 4.2 Designer 拆壳

1. `src/DesignerShell.qml` 内联右侧检查器面板 → `designer/qml/components/DesignerInspectorPanel.qml`
2. DesignerShell 引用更新为 `DesignerComponents.DesignerInspectorPanel`

### 4.3 Runtime Legacy 迁移

1. `runtime/components/IndustrialMetricCard.qml` → `runtime/qml/components/legacy/IndustrialMetricCard.qml`
2. `runtime/components/IndustrialSummaryStrip.qml` → `runtime/qml/components/legacy/IndustrialSummaryStrip.qml`
3. `runtime/components/IndustrialTrendPanel.qml` → `runtime/qml/components/legacy/IndustrialTrendPanel.qml`
4. `runtime/components/IndustrialVideoP0JointBand.qml` → `runtime/qml/components/legacy/IndustrialVideoP0JointBand.qml`
5. `legacy/qmldir` 扩充到 17 个组件
6. `resources.qrc`：移除所有 `runtime/components/` 引用，只保留 `runtime/qml/components/legacy/` 路径

### 4.4 V1 正式样例工程实质提升

1. **统一命名**：统一项目标题/页面标题/标签命名（中文正式命名）
2. **页面角色明确**：3 张 P0 页角色明确（role 字段）
3. **增强 bindingModels**：15+ 个 binding models 分布在 overview/video/detail 页面
4. **增强 actionModels**：8+ 个 action models（switchPage, showDetail）
5. **扩展标签**：9 个项目标签（plant_status, alarm_count, motor_speed, valve_position, tank_level, energy_kwh, temperature, humidity, pressure）

### 4.5 PR-BP 真实迁移

1. **Designer 拆壳**：
   - `src/DesignerShell.qml` 内联左侧面板 → `designer/qml/components/DesignerLeftPanel.qml`
   - DesignerShell 引用更新为 `DesignerComponents.DesignerLeftPanel`

2. **overview/video 启用 qmldir 模块化导入**：
   - 更新 `runtime/qml/components/overview/qmldir` 和 `runtime/qml/components/video/qmldir`
   - 修改模板文件导入方式，使用模块导入替代相对路径导入

3. **干净仓库检查脚本化**：
   - 在 `tools/product/Invoke-ProductPipeline.ps1` 末尾添加 git 状态检查
   - 确保流水线执行后仓库处于干净状态

4. **V1 正式样例工程进一步提升**：
   - 新增 `production_rate`、`efficiency`、`uptime_hours` 三个 tag，丰富 bindingModels 数据

5. **Runtime 减 legacy**：
   - `runtime/qml/components/legacy/IndustrialVideoP0JointBand.qml` → `runtime/qml/components/video/IndustrialVideoP0JointBand.qml`
   - 更新 `runtime/qml/components/video/qmldir`，添加 IndustrialVideoP0JointBand 组件
   - 修改 `runtime/templates/IndustrialVideoP0Template.qml`，使用 VideoComponents 导入替代 IndustrialComponents

### 4.6 干净仓库强证据

1. **清理旧 build 目录**：移除所有旧的 build 子目录
2. **最终 git status 要求**：必须显示干净工作树
3. **无临时文件**：移除所有临时/调试文件

## 5. 下一轮迁移优先级

1. 继续压缩 `src/DesignerShell.qml` 历史实现，把剩余内联区块迁到 `designer/qml/components/`
2. 为 overview/video 组件组启用 qmldir 模块化导入
3. 继续扩充 `examples/projects/v1/` V1 样例工程内容
4. 在 CI/CD 流水线中强制干净仓库状态检查

## 6. examples/projects 边界

- `examples/projects/regression/`：正式回归样例，服务 smoke/regression/pipeline。
- `examples/projects/v1/`：**正式 V1 交付样例目录**，PR-BO 已实质提升为正式交付样例。
- `examples/projects/experimental/`：临时或实验性样例目录。

## 7. tools 边界

- `tools/product/`：负责 configure/build/install/package/pipeline 编排。
- `tools/validation/`：负责 smoke、regression、encoding 等验证动作。
- `tools/validation/core/`：验证脚本共用函数与内部辅助。
- `tools/validation/regression/`：正式回归实现。
- `tools/validation/smoke/`：Designer / Runtime 短时验证（含 offscreen 平台支持）。

## 8. legacy 只减不增约束

### runtime/components/ DEPRECATED

| 约束 | 说明 |
|------|------|
| 不新增 | 禁止向 `runtime/components/` 添加任何新组件 |
| 只迁移 | 残留组件只迁移出，不原地修改 |
| 最终目标 | 此目录在 V2 前清空或仅保留极少量已退役组件占位 |
| PR-BO 进展 | 已迁移 4 个组件，累计迁移 17 个组件，残留 0 个 |

### src/ 只减不增

| 约束 | 说明 |
|------|------|
| 不新增 | 禁止向 `src/` 添加任何新文件 |
| 持续压缩 | 活跃区块继续迁移到 `designer/qml/` |
| 最终目标 | `src/` 仅保留最小兼容层，不承载活跃业务逻辑 |
| PR-BO 进展 | 已拆出 DesignerInspectorPanel，壳继续变薄 |

## 9. PR-BO 架构文档更新

- **更新** `business-tech-directory-mapping-v1.md`：新增顶层 build/ 规则、Designer 拆壳详情、Runtime 17 组件迁移清单、V1 样例工程实质提升详情、干净仓库强证据要求
- **更新** `repository-structure-v1-map.md`：新增 PR-BO 迁移清单、顶层 build/ 规则、legacy 只减不增约束进展、V1 样例工程实质提升详情、干净仓库强证据要求
