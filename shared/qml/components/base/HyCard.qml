pragma ComponentBehavior: Bound

import QtQuick
import "../theme/ThemeTokens.qml"

Rectangle {
    id: root

    property bool hoverable: false
    property bool selected: false

    color: selected ? ThemeTokens.colorAccentSoft : ThemeTokens.colorBgSurface
    radius: ThemeTokens.radiusLg
    border.width: 1
    border.color: selected ? ThemeTokens.colorAccent : ThemeTokens.colorBorder

    layer.enabled: hoverable || selected
    layer.effect: DropShadow {
        color: ThemeTokens.shadowColor
        radius: selected ? ThemeTokens.shadowBlurMid : ThemeTokens.shadowBlurLow
        samples: 16
        blurRadius: selected ? 8 : 4
        opacity: selected ? ThemeTokens.shadowOpacityMid : ThemeTokens.shadowOpacityLow
        y: selected ? 4 : 2
    }

    MouseArea {
        anchors.fill: parent
        visible: hoverable
        hoverEnabled: true
        onEntered: {
            root.border.color = ThemeTokens.colorBorderHover
        }
        onExited: {
            root.border.color = selected ? ThemeTokens.colorAccent : ThemeTokens.colorBorder
        }
    }
}