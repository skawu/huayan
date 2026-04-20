pragma ComponentBehavior: Bound

import QtQuick
import "../../theme" as Theme

Rectangle {
    id: root

    property var tokens: Theme.HyDesignTokens {}
    property color panelColor: tokens.colorBgPanel
    property color borderColor: tokens.colorBorder
    property int cornerRadius: tokens.radiusLg
    property real panelOpacity: 1.0

    radius: cornerRadius
    color: panelColor
    border.width: tokens.borderThin
    border.color: borderColor
    opacity: panelOpacity
}
