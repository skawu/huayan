pragma ComponentBehavior: Bound

import QtQuick
import "." as IndustrialComponents

Item {
    id: root

    property var theme
    property var cards: []
    property real cardWidth: 244
    property real cardHeight: 116
    property real cardSpacing: 16

    Rectangle {
        anchors.fill: parent
        radius: 18
        color: "#0b1722"
        border.width: 1
        border.color: root.theme.themeLine
        opacity: 0.96
    }

    Rectangle {
        x: 14
        y: 12
        width: parent.width - 28
        height: 24
        radius: 8
        color: "#11283b"
        border.width: 1
        border.color: root.theme.themeSoftLine

        Row {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: 12
            spacing: 12

            Text { text: "KPI BAND"; color: root.theme.themeAccent; font.pixelSize: 10; font.bold: true }
            Text { text: "Throughput / Load / Storage / Dispatch"; color: root.theme.themeMuted; font.pixelSize: 10 }
            Text { text: "Shift posture"; color: root.theme.themeText; font.pixelSize: 10; font.bold: true }
        }
    }

    Repeater {
        model: root.cards

        delegate: IndustrialComponents.IndustrialMetricCard {
            required property int index
            required property var modelData
            x: 16 + index * ((modelData.w || root.cardWidth) + root.cardSpacing)
            y: 42
            width: modelData.w || root.cardWidth
            height: root.cardHeight
            title: modelData.title
            value: modelData.value
            unit: modelData.unit
            toneColor: modelData.tone
            panelColor: root.theme.themeSurface
            lineColor: root.theme.themeLine
            textColor: root.theme.themeText
            mutedTextColor: root.theme.themeMuted
        }
    }
}
