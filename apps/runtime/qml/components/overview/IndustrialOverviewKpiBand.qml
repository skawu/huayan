pragma ComponentBehavior: Bound

import QtQuick
import "../base" as BaseComponents
import "../../theme" as Theme

Item {
    id: root

    property var theme
    property var cards: []
    property real cardWidth: 244
    property real cardHeight: 116
    property real cardSpacing: 16
    readonly property var tokens: Theme.HyDesignTokens {}

    BaseComponents.HyPanelContainer {
        anchors.fill: parent
        panelColor: root.tokens.colorBgPanel
        borderColor: root.tokens.colorBorder
        cornerRadius: root.tokens.radiusLg
        panelOpacity: 0.96
    }

    BaseComponents.HyPanelContainer {
        x: root.tokens.spaceMd + 2
        y: root.tokens.spaceMd
        width: parent.width - (root.tokens.spaceMd + 2) * 2
        height: root.tokens.spaceXl
        panelColor: root.tokens.colorBgPanelAlt
        borderColor: root.tokens.colorBorderSoft
        cornerRadius: root.tokens.radiusSm

        Row {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: root.tokens.spaceMd
            spacing: root.tokens.spaceMd

            Text { text: "KPI BAND"; color: root.tokens.colorAccent; font.pixelSize: root.tokens.fontXs; font.bold: true }
            Text { text: "Throughput / Load / Storage / Dispatch"; color: root.tokens.colorTextSecondary; font.pixelSize: root.tokens.fontXs }
            Text { text: "Shift posture"; color: root.tokens.colorTextPrimary; font.pixelSize: root.tokens.fontXs; font.bold: true }
        }
    }

    Repeater {
        model: root.cards

        delegate: BaseComponents.HyMetricCardBase {
            required property int index
            required property var modelData
            x: root.tokens.spaceLg + index * ((modelData.w || root.cardWidth) + root.cardSpacing)
            y: 42
            width: modelData.w || root.cardWidth
            height: root.cardHeight
            title: modelData.title
            value: modelData.value
            unit: modelData.unit
            toneColor: modelData.tone
        }
    }
}
