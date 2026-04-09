pragma ComponentBehavior: Bound

import QtQuick
import "." as IndustrialComponents

Item {
    id: root

    property var theme
    property string title: ""
    property string subtitle: ""
    property var statusItems: []

    Rectangle {
        anchors.fill: parent
        radius: 18
        color: "#0a1621"
        border.width: 1
        border.color: root.theme.themeLine
        opacity: 0.46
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
