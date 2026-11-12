pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import "../../theme"

Button {
    id: root

    property variant buttonType: "primary"
    property bool elevated: false

    implicitWidth: 120
    implicitHeight: 40

    padding: HyThemeTokens.spaceMd

    contentItem: Text {
        text: root.text
        color: root.buttonType === "primary" ? HyThemeTokens.pageSurfaceDeep : HyThemeTokens.colorTextPrimary
        font.pixelSize: HyThemeTokens.fontMd
        font.family: HyThemeTokens.fontBody
        font.bold: true
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: HyThemeTokens.radiusMd
        color: root.down ? (root.buttonType === "primary" ? HyThemeTokens.colorAccentHover : HyThemeTokens.colorBgOverlay)
            : root.hovered ? (root.buttonType === "primary" ? HyThemeTokens.colorAccentHover : HyThemeTokens.colorBgPanel)
            : (root.buttonType === "primary" ? HyThemeTokens.colorAccent : HyThemeTokens.colorBgSurface)
        border.width: 1
        border.color: root.buttonType !== "primary" ? HyThemeTokens.colorBorder : "transparent"

        layer.enabled: elevated
        layer.effect: DropShadow {
            color: HyThemeTokens.shadowColor
            radius: HyThemeTokens.shadowBlurMid
            samples: 16
            blurRadius: 8
            opacity: HyThemeTokens.shadowOpacityMid
            y: 4
        }
    }
}