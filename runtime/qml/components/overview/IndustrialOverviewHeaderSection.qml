pragma ComponentBehavior: Bound

import QtQuick
import "../../../components" as IndustrialComponents
import "../base" as BaseComponents
import "../../theme" as Theme

Item {
    id: root

    property var theme
    property string title: ""
    property string subtitle: ""
    property var statusItems: []
    property string sectionTag: "OVERVIEW P0"
    readonly property var tokens: Theme.HyDesignTokens {}

    BaseComponents.HyPanelContainer {
        anchors.fill: parent
        panelColor: root.tokens.colorBgPanel
        borderColor: root.tokens.colorBorder
        cornerRadius: root.tokens.radiusLg
        panelOpacity: 0.56
    }

    BaseComponents.HyStatusBadge {
        x: root.tokens.spaceLg + 2
        y: root.tokens.spaceMd + 2
        text: root.sectionTag
        toneColor: root.tokens.colorAccent
    }

    Rectangle {
        x: 168
        y: 25
        width: 198
        height: root.tokens.dividerThin + 1
        radius: 1
        color: root.tokens.colorAccent
        opacity: 0.78
    }

    IndustrialComponents.IndustrialPageHeader {
        anchors.fill: parent
        title: root.title
        subtitle: root.subtitle
        statusItems: root.statusItems
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        accentColor: root.theme.themeAccent
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
        statusPanelColor: root.theme.themeSurfaceAlt
        statusLineColor: root.theme.themeSoftLine
    }
}
