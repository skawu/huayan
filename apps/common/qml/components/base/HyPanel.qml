pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"

Rectangle {
    id: root

    property bool elevated: false
    property int elevation: elevated ? 2 : 0

    color: HyThemeTokens.colorBgPanel
    radius: HyThemeTokens.radiusMd
    border.width: 1
    border.color: HyThemeTokens.colorBorder

    layer.enabled: elevation > 0
    layer.effect: DropShadow {
        color: HyThemeTokens.shadowColor
        radius: elevation === 1 ? HyThemeTokens.shadowBlurLow : elevation === 2 ? HyThemeTokens.shadowBlurMid : HyThemeTokens.shadowBlurHigh
        samples: 16
        blurRadius: elevation === 1 ? 4 : elevation === 2 ? 8 : 12
        opacity: elevation === 1 ? HyThemeTokens.shadowOpacityLow : elevation === 2 ? HyThemeTokens.shadowOpacityMid : HyThemeTokens.shadowOpacityHigh
        y: elevation * 2
    }
}