pragma ComponentBehavior: Bound

import QtQuick

QtObject {
    // 华颜运行时样式令牌。
    // 所有产品化基础组件优先从这里取值，避免在页面模板和壳层里继续散落视觉常量。

    // Colors aligned with shared ThemeTokens (`.agents/skills/ui-ux-pro/` skill)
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

    readonly property int spaceXs: 4
    readonly property int spaceSm: 8
    readonly property int spaceMd: 12
    readonly property int spaceLg: 16
    readonly property int spaceXl: 24

    readonly property int radiusSm: 6
    readonly property int radiusMd: 10
    readonly property int radiusLg: 16
    readonly property int radiusXl: 20

    readonly property int borderThin: 1
    readonly property int dividerThin: 1

    readonly property int fontXs: 10
    readonly property int fontSm: 11
    readonly property int fontMd: 13
    readonly property int fontLg: 16
    readonly property int fontXl: 20

    readonly property real shadowElevationLow: 0.0
    readonly property real shadowElevationMid: 2.0
    readonly property real shadowElevationHigh: 4.0
    readonly property real shadowElevationHighest: 8.0
    readonly property real shadowBlurLow: 6.0
    readonly property real shadowBlurMid: 12.0
    readonly property real shadowBlurHigh: 20.0
    readonly property color shadowColorBase: "#000000"
    readonly property real shadowAlphaLow: 0.15
    readonly property real shadowAlphaMid: 0.25
    readonly property real shadowAlphaHigh: 0.35

    readonly property real opacityDisabled: 0.38
    readonly property real opacityIdle: 0.62
    readonly property real opacityNormal: 1.0
    readonly property real opacityHover: 0.85
    readonly property real opacityActive: 1.0
    readonly property real opacityEmphasisHigh: 1.0
    readonly property real opacityEmphasisMid: 0.78
    readonly property real opacityEmphasisLow: 0.56
    readonly property real opacityOverlay: 0.60

    readonly property color stateNormal: colorAccent
    readonly property color stateSuccess: colorSuccess
    readonly property color stateWarning: colorWarning
    readonly property color stateDanger: colorDanger
    readonly property real statePulseSpeed: 1.2
    readonly property int stateTransitionMs: 200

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
}
