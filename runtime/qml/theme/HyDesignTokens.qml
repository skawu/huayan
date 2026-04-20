pragma ComponentBehavior: Bound

import QtQuick

QtObject {
    // 华颜样式令牌 Phase 1：颜色、间距、圆角、描边、字号。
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
}
