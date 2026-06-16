pragma ComponentBehavior: Bound

import QtQuick
import "../common" as CommonComponents

Item {
    id: root

    property var theme
    property var statusItems: []

    property string title: "JOINT VIDEO COMMAND"
    property string subtitle: "video wall / alarm verification / operator response / field dispatch coordination"

    anchors.fill: parent

    CommonComponents.IndustrialPageHeader {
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
