pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"

Rectangle {
    id: root

    property bool hoverable: false
    property bool selected: false

    color: selected ? HyThemeTokens.colorAccentSoft : HyThemeTokens.colorBgSurface
    radius: HyThemeTokens.radiusLg
    border.width: 1
    border.color: selected ? HyThemeTokens.colorAccent : HyThemeTokens.colorBorder

    layer.enabled: hoverable || selected
    layer.effect: DropShadow {
        color: HyThemeTokens.shadowColor
        radius: selected ? HyThemeTokens.shadowBlurMid : HyThemeTokens.shadowBlurLow
        samples: 16
        blurRadius: selected ? 8 : 4
        opacity: selected ? HyThemeTokens.shadowOpacityMid : HyThemeTokens.shadowOpacityLow
        y: selected ? 4 : 2
    }

    MouseArea {
        anchors.fill: parent
        visible: hoverable
        hoverEnabled: true
        onEntered: {
            root.border.color = HyThemeTokens.colorBorderHover
        }
        onExited: {
            root.border.color = selected ? HyThemeTokens.colorAccent : HyThemeTokens.colorBorder
        }
    }
}