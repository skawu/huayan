pragma ComponentBehavior: Bound

import QtQuick

import "../components" as IndustrialComponents

Item {
    id: root

    property var theme
    property var items: []

    anchors.fill: parent

    IndustrialComponents.IndustrialSummaryStrip {
        anchors.fill: parent
        items: root.items
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        blockColor: root.theme.themeSurfaceAlt
        blockLineColor: root.theme.themeSoftLine
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }
}
