pragma ComponentBehavior: Bound

import QtQuick
import "." as IndustrialComponents

IndustrialComponents.IndustrialSummaryStrip {
    id: root

    property var theme
    property var summaryItems: []

    items: root.summaryItems
    panelColor: root.theme.themeSurfaceDeep
    lineColor: root.theme.themeLine
    blockColor: root.theme.themeSurfaceAlt
    blockLineColor: root.theme.themeSoftLine
    textColor: root.theme.themeText
    mutedTextColor: root.theme.themeMuted
}
