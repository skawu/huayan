pragma ComponentBehavior: Bound

import QtQuick

QtObject {
    readonly property color colorBgBase: "#07111a"
    readonly property color colorBgSurface: "#0d1d2b"
    readonly property color colorBgPanel: "#102637"
    readonly property color colorBgPanelAlt: "#132332"
    readonly property color colorBgOverlay: "#1a3448"

    readonly property color colorBorder: "#214767"
    readonly property color colorBorderSoft: "#17364d"
    readonly property color colorBorderHover: "#2dc6ff"

    readonly property color colorAccent: "#2dc6ff"
    readonly property color colorAccentHover: "#5ce1ff"
    readonly property color colorAccentSoft: "#143d54"

    readonly property color colorSuccess: "#4bd6a3"
    readonly property color colorSuccessSoft: "#143d34"

    readonly property color colorWarning: "#ffb24d"
    readonly property color colorWarningSoft: "#3d2d14"

    readonly property color colorDanger: "#ff6f6f"
    readonly property color colorDangerSoft: "#3d1f1f"

    readonly property color colorTextPrimary: "#dbe8f2"
    readonly property color colorTextSecondary: "#7e97ac"
    readonly property color colorTextDisabled: "#4a657a"

    readonly property int spaceXxs: 4
    readonly property int spaceXs: 6
    readonly property int spaceSm: 8
    readonly property int spaceMd: 12
    readonly property int spaceLg: 16
    readonly property int spaceXl: 24
    readonly property int spaceXxl: 32

    readonly property int radiusSm: 6
    readonly property int radiusMd: 10
    readonly property int radiusLg: 14
    readonly property int radiusXl: 18

    readonly property int borderThin: 1
    readonly property int borderNormal: 2
    readonly property int borderThick: 3

    readonly property int fontXxs: 10
    readonly property int fontXs: 11
    readonly property int fontSm: 12
    readonly property int fontMd: 14
    readonly property int fontLg: 16
    readonly property int fontXl: 20
    readonly property int fontXxl: 24
    readonly property int fontDisplay: 32
    readonly property int fontHero: 42

    readonly property string fontHeading: "Bahnschrift"
    readonly property string fontBody: "Segoe UI"
    readonly property string fontMono: "Consolas"

    readonly property real shadowElevationLow: 1.0
    readonly property real shadowElevationMid: 3.0
    readonly property real shadowElevationHigh: 6.0
    readonly property real shadowBlurLow: 8.0
    readonly property real shadowBlurMid: 16.0
    readonly property real shadowBlurHigh: 24.0
    readonly property color shadowColor: "#000000"
    readonly property real shadowOpacityLow: 0.15
    readonly property real shadowOpacityMid: 0.25
    readonly property real shadowOpacityHigh: 0.35

    readonly property real opacityDisabled: 0.38
    readonly property real opacityHover: 0.85
    readonly property real opacityActive: 1.0

    readonly property int transitionFast: 150
    readonly property int transitionNormal: 250
    readonly property int transitionSlow: 400

    readonly property int elevationLevel1: 1
    readonly property int elevationLevel2: 2
    readonly property int elevationLevel3: 3
    readonly property int elevationLevel4: 4
}