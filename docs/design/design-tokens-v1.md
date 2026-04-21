# 设计令牌 V1（华颜）

## 1. 目标
- 建立可复用、可落地的样式令牌入口，避免页面内硬编码视觉值。
- 为 Runtime 与 Designer 统一视觉语义提供基础。

## 2. 令牌入口

| 层级 | 路径 | 说明 |
|------|------|------|
| Runtime 令牌 | `runtime/qml/theme/HyDesignTokens.qml` | Runtime 活跃路径使用 |
| 共享令牌映射层 | `shared/designtokens/HySharedDesignTokens.qml` | Designer 与 Runtime 共用 |

## 3. 令牌分层与命名 Phase 2

### 颜色
- 背景色：`colorBgBase / colorBgPanel / colorBgPanelAlt`
- 边框色：`colorBorder / colorBorderSoft`
- 强调色：`colorAccent`
- 语义色：`colorSuccess / colorWarning / colorDanger`
- 文本色：`colorTextPrimary / colorTextSecondary`

### 间距
- `spaceXs / spaceSm / spaceMd / spaceLg / spaceXl`

### 圆角
- `radiusSm / radiusMd / radiusLg / radiusXl`

### 描边
- `borderThin / dividerThin`

### 字号
- `fontXs / fontSm / fontMd / fontLg / fontXl`

### 阴影 / 层级对比 Phase 2 新增
- `shadowElevationLow / shadowElevationMid / shadowElevationHigh / shadowElevationHighest`
- `shadowBlurLow / shadowBlurMid / shadowBlurHigh`
- `shadowColorBase`
- `shadowAlphaLow / shadowAlphaMid / shadowAlphaHigh`

### 透明度层级 Phase 2 新增
- `opacityDisabled / opacityIdle / opacityNormal / opacityHover / opacityActive`
- `opacityEmphasisHigh / opacityEmphasisMid / opacityEmphasisLow / opacityOverlay`

### 状态变化 Phase 2 新增
- `stateNormal / stateSuccess / stateWarning / stateDanger`
- `statePulseSpeed / stateTransitionMs`

## 4. 使用规则
- 新基础组件必须优先使用令牌，不允许写死颜色和圆角。
- 页面层组件允许保留少量过渡值，但需逐步替换到令牌。
- 同一语义（例如状态色）只能使用统一令牌，避免同义多值。
- 共享令牌映射层（`HySharedDesignTokens`）为 Designer 与 Runtime 共用，优先从 Runtime 令牌同步。

## 5. 下一轮计划
1. 继续扩大 Runtime 活跃区块接入范围。
2. Designer 活跃信息面板全面接入同一套共享令牌入口。
3. 扩展阴影令牌在面板组件中的实际应用。
4. 给组件元数据增加"样式令牌推荐项"字段。
