pragma ComponentBehavior: Bound

import QtQuick

QtObject {
    // 华颜共享样式令牌映射层。
    // Runtime 维护主令牌，Designer 通过共享映射读取同一套语义值，
    // 避免壳层组件继续写死颜色、间距、圆角和状态色。
    //
    // 批 1 值对齐（HR-06 D105/D106/D107 裁定，2026-09-19）：
    //   canonical = `HyTokens`(原子值域) + `HyTheme`(语义层)。
    //   本文件与 `HyDesignTokens` 属**零独有**重复源 ⇒ 值对齐到 canonical。
    //   注意：本组为 **HSDT 组**（Designer 侧 `SharedTokens.HySharedDesignTokens {}`），
    //   对齐后其消费者（≤5 文件/项）视觉会变化，属 D107-b=A 已接受的变更。

    // 颜色语义
    readonly property color colorBgBase: "#1A1A2E"
    readonly property color colorBgPanel: "#16213E"
    readonly property color colorBgPanelAlt: "#0F3460"
    readonly property color colorBorder: "#2A3A55"
    readonly property color colorBorderSoft: "#1E2D45"
    readonly property color colorAccent: "#2196F3"
    readonly property color colorSuccess: "#4CAF50"
    readonly property color colorWarning: "#FFA500"
    readonly property color colorDanger: "#FF4444"
    readonly property color colorTextPrimary: "#E0E0E0"
    readonly property color colorTextSecondary: "#9E9E9E"

    // 间距
    readonly property int spaceXs: 4
    readonly property int spaceSm: 8
    readonly property int spaceMd: 12
    readonly property int spaceLg: 16
    readonly property int spaceXl: 24

    // 圆角（R1 对齐：10→8 · 16→12 · 20→16）
    readonly property int radiusSm: 6
    readonly property int radiusMd: 8
    readonly property int radiusLg: 12
    readonly property int radiusXl: 16

    // 描边
    readonly property int borderThin: 1
    readonly property int dividerThin: 1

    // 信息密度 / 分隔
    readonly property int densityCompactPadding: 4
    readonly property int densityNormalPadding: 8
    readonly property int densityRelaxedPadding: 12
    readonly property int dividerHair: 1
    readonly property int dividerSoft: 2
    readonly property real dividerOpacity: 0.15
    readonly property color dividerColor: colorBorderSoft
    readonly property int lineHeightTight: 14
    readonly property int lineHeightNormal: 18
    readonly property int lineHeightRelaxed: 24

    // 字号
    readonly property int fontXs: 10
    readonly property int fontSm: 11
    readonly property int fontMd: 13
    readonly property int fontLg: 16
    readonly property int fontXl: 20

    // 阴影 / 层级（R1 对齐：blur 6→4 · 12→8 · 20→16；alpha .15→.08 · .25→.12 · .35→.16）
    readonly property real shadowElevationLow: 0.0
    readonly property real shadowElevationMid: 2.0
    readonly property real shadowElevationHigh: 4.0
    readonly property real shadowElevationHighest: 8.0
    readonly property real shadowBlurLow: 4
    readonly property real shadowBlurMid: 8
    readonly property real shadowBlurHigh: 16
    readonly property color shadowColorBase: "#1B2633"
    readonly property real shadowAlphaLow: 0.08
    readonly property real shadowAlphaMid: 0.12
    readonly property real shadowAlphaHigh: 0.16

    // 透明度层级
    readonly property real opacityDisabled: 0.38
    readonly property real opacityIdle: 0.62
    readonly property real opacityNormal: 1.0
    readonly property real opacityHover: 0.85
    readonly property real opacityActive: 1.0
    readonly property real opacityEmphasisHigh: 1.0
    readonly property real opacityEmphasisMid: 0.78
    readonly property real opacityEmphasisLow: 0.56
    readonly property real opacityOverlay: 0.60

    // 状态语义
    readonly property color stateNormal: colorAccent
    readonly property color stateSuccess: colorSuccess
    // R1 对齐：canonical `HyTokens.stateWarning=#D88700`（原为 colorWarning 别名 ⇒ 值冲突）
    readonly property color stateWarning: "#D88700"
    readonly property color stateDanger: colorDanger
    readonly property real statePulseSpeed: 1.2
    readonly property int stateTransitionMs: 200

    // ── 产品页面色板（`page*`，D111-a=A）：与 `HyDesignTokens`/`ThemeTokens` **同值**（三宿主需保持一致）。
    readonly property color pageSurfaceDeep: "#08111A"
    readonly property color pageSurfaceRaised: "#1B2838"
    readonly property color pageAccentPrimary: "#4EB2FF"
    readonly property color pageAccentStrong: "#2563EB"
    readonly property color pageSuccess: "#24D18B"
    readonly property color pageDanger: "#F44336"
    readonly property color pageWarning: "#FF9F43"
    readonly property color pageWarningAmber: "#FFC107"
    readonly property color pageTextPrimary: "#E6F0FB"
    readonly property color pageTextSecondary: "#8DA5BF"
}
