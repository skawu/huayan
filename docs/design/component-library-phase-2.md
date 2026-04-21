# 组件库 Phase 2（华颜）

## 1. 第二批产品化基础组件

| 组件名 | 路径 | 说明 |
|--------|------|------|
| `HySectionHeader` | `runtime/qml/components/phase2/` | Section Header / 标题条壳 |
| `HySummaryRailItem` | `runtime/qml/components/phase2/` | Summary Rail Item / 侧栏摘要项壳 |
| `HyBottomSummaryBand` | `runtime/qml/components/phase2/` | Bottom Summary Band / 底部摘要带壳 |
| `HyAlarmTableRow` | `runtime/qml/components/phase2/` | Table / Alarm Row 基础壳 |
| `HyToolbarStrip` | `runtime/qml/components/phase2/` | Toolbar / Info Strip 基础壳 |
| `HyDataField` | `runtime/qml/components/phase2/` | Data Field / Labeled Value 壳 |

## 2. 共享令牌映射层

路径：`shared/designtokens/HySharedDesignTokens.qml`

Designer 与 Runtime 共用同一套语义化令牌，Phase 2 新增：
- 阴影 / 层级对比令牌（`shadowElevation*`、`shadowBlur*`、`shadowAlpha*`）
- 透明度层级令牌（`opacityDisabled`、`opacityIdle`、`opacityNormal`、`opacityHover`、`opacityActive`、`opacityEmphasis*`）
- 状态态变化令牌（`stateNormal`、`stateSuccess`、`stateWarning`、`stateDanger`、`statePulseSpeed`、`stateTransitionMs`）

## 3. 活跃区块接入结果

### Designer 活跃区块
- `DesignerInfoCard`：已接入 `HySharedDesignTokens`，替换硬编码颜色/圆角/字号。
- `DesignerBottomPanel`：从 `DesignerShell.qml` 提取为独立组件，接入共享令牌。

### Runtime 活跃区块
- `IndustrialOverviewSummaryRail`：已接入 `HyDesignTokens`，替换硬编码视觉值（颜色、圆角、间距、字号）。
- `IndustrialOverviewBottomSummary`：已接入 `HyDesignTokens`，替换硬编码视觉值。

## 4. 下一轮计划
1. 继续扩大 Runtime 活跃区块接入范围（第三张 P0 视频页的 Operations Rail 或 Joint Band）。
2. 在 Designer 的 `BindingsActionsPanel` 或 `TemplateEntryPanel` 接入共享令牌。
3. 第二批组件在真实 Runtime 页面中开始替代旧硬编码区块。
4. 组件元数据继续补齐第二批组件的样式推荐字段。
