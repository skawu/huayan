pragma ComponentBehavior: Bound

import QtQuick
import "." as IndustrialComponents

Item {
    id: root

    property var theme
    property var summaryItems: []

    Rectangle {
        anchors.fill: parent
        radius: 18
        color: root.theme.themeSurfaceDeep
        border.width: 1
        border.color: root.theme.themeLine
    }

    Rectangle {
        x: 18
        y: 54
        width: parent.width - 36
        height: 1
        color: root.theme.themeSoftLine
        opacity: 0.34
    }

    Rectangle {
        x: 18
        y: 70
        width: parent.width - 36
        height: parent.height - 86
        radius: 14
        color: "#0b1722"
        border.width: 1
        border.color: "#183042"
        opacity: 0.72
    }

    Rectangle {
        x: 16
        y: 12
        width: parent.width - 32
        height: 24
        radius: 8
        color: "#102335"
        border.width: 1
        border.color: root.theme.themeSoftLine

        Row {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: 10
            spacing: 12

            Text { text: "OPERATIONS"; color: root.theme.themeAccent; font.pixelSize: 10; font.bold: true }
            Text { text: "Production / Storage / Alarm / Notes"; color: root.theme.themeMuted; font.pixelSize: 10 }
        }
    }

    IndustrialComponents.IndustrialSummaryStrip {
        x: 8
        y: 56
        width: parent.width - 16
        height: parent.height - 64
        items: root.summaryItems
        panelColor: "transparent"
        lineColor: "transparent"
        blockColor: "#0d1b28"
        blockLineColor: "#162c3c"
        textColor: root.theme.themeText
        mutedTextColor: root.theme.themeMuted
    }
}
