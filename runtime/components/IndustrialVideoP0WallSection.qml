pragma ComponentBehavior: Bound

import QtQuick

import "../components" as IndustrialComponents

Item {
    id: root

    property var theme
    property var tiles: []

    anchors.fill: parent

    IndustrialComponents.IndustrialPanelSurface {
        anchors.fill: parent
        title: "Joint Video Wall"
        subtitle: "line watch / split watch / reclaim watch / dispatch watch"
        panelColor: root.theme.themeSurfaceDeep
        lineColor: root.theme.themeLine
        titleColor: root.theme.themeText
        subtitleColor: root.theme.themeMuted

        Grid {
            columns: 3
            rowSpacing: 14
            columnSpacing: 14

            Repeater {
                model: root.tiles

                delegate: IndustrialComponents.IndustrialVideoTile {
                    required property var modelData
                    width: 452
                    height: 256
                    title: modelData.title
                    statusText: modelData.statusText
                    footerText: modelData.footerText
                    state: modelData.state
                    panelColor: root.theme.themeSurfaceAlt
                    lineColor: root.theme.themeLine
                    textColor: root.theme.themeText
                    mutedTextColor: root.theme.themeMuted
                }
            }
        }
    }
}
