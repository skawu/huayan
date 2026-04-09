pragma ComponentBehavior: Bound

import QtQuick
import "." as IndustrialComponents

Item {
    id: root

    property var theme
    property string title: ""
    property string subtitle: ""
    property var statusItems: []
    property string sectionTag: "OVERVIEW P0"

    Rectangle {
        anchors.fill: parent
        radius: 18
        color: "#0a1621"
        border.width: 1
        border.color: root.theme.themeLine
        opacity: 0.56
    }

    Rectangle {
        x: 18
        y: 14
        width: 134
        height: 24
        radius: 8
        color: "#0f2434"
        border.width: 1
        border.color: root.theme.themeSoftLine

        Text {
            anchors.centerIn: parent
            text: root.sectionTag
            color: root.theme.themeAccent
            font.pixelSize: 10
            font.bold: true
        }
    }

    Rectangle {
        x: 168
        y: 25
        width: 198
        height: 2
        radius: 1
        color: root.theme.themeAccent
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
