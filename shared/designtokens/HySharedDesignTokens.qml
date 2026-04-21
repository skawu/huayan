pragma ComponentBehavior: Bound

import QtQuick

QtObject {
    // 华颜共享样式令牌映射层
    // Designer / Runtime 共用同一套语义化令牌
    // Runtime 侧：runtime/qml/theme/HyDesignTokens.qml
    // Designer 侧：通过本映射层接入

    // 颜色语义（从 Runtime 令牌映射）
    readonly property color colorBgBase: "#07111a"
    readonly property color colorBgPanel: "#0d1d2b"
    readonly property color colorBgPanelAlt: "#102637"
    readonly property color colorBorder: "#214767"
    readonly property color colorBorderSoft: "#17364d"
    readonly property color colorAccent: "#2dc6ff"
    readonly property color colorSuccess: "#4bd6a3"
    readonly property color colorWarning: "#ffb24d"
    readonly property color colorDanger: "#ff6f6f"
    readonly property color colorTextPrimary: "#dbe8f2"
    readonly property color colorTextSecondary: "#7e97ac"

    // 间距
    readonly property int spaceXs: 4
    readonly property int spaceSm: 8
    readonly property int spaceMd: 12
    readonly property int spaceLg: 16
    readonly property int spaceXl: 24

    // 圆角
    readonly property int radiusSm: 6
    readonly property int radiusMd: 10
    readonly property int radiusLg: 16
    readonly property int radiusXl: 20

    // 描边
    readonly property int borderThin: 1
    readonly property int dividerThin: 1

    // 信息密度 / 分隔 Phase BI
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

    // 阴影 / 层级对比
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

    // 状态变化
    readonly property color stateNormal: colorAccent
    readonly property color stateSuccess: colorSuccess
    readonly property color stateWarning: colorWarning
    readonly property color stateDanger: colorDanger
    readonly property real statePulseSpeed: 1.2
    readonly property int stateTransitionMs: 200
}
