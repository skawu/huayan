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

    Repeater {
        model: root.cards

        delegate: IndustrialComponents.IndustrialMetricCard {
            required property int index
            required property var modelData
            x: index * (root.cardWidth + root.cardSpacing)
            y: 0
            width: root.cardWidth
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
