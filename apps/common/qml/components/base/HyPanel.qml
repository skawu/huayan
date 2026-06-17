pragma ComponentBehavior: Bound

import QtQuick
import "../theme/ThemeTokens.qml"

Rectangle {
    id: root

    property bool elevated: false
    property int elevation: elevated ? 2 : 0

    color: ThemeTokens.colorBgPanel
    radius: ThemeTokens.radiusMd
    border.width: 1
    border.color: ThemeTokens.colorBorder

    layer.enabled: elevation > 0
    layer.effect: DropShadow {
        color: ThemeTokens.shadowColor
        radius: elevation === 1 ? ThemeTokens.shadowBlurLow : elevation === 2 ? ThemeTokens.shadowBlurMid : ThemeTokens.shadowBlurHigh
        samples: 16
        blurRadius: elevation === 1 ? 4 : elevation === 2 ? 8 : 12
        opacity: elevation === 1 ? ThemeTokens.shadowOpacityLow : elevation === 2 ? ThemeTokens.shadowOpacityMid : ThemeTokens.shadowOpacityHigh
        y: elevation * 2
    }
}