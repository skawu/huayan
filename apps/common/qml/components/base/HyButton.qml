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

    padding: ThemeTokens.spaceMd

    contentItem: Text {
        text: root.text
        color: root.buttonType === "primary" ? ThemeTokens.pageSurfaceDeep : ThemeTokens.colorTextPrimary
        font.pixelSize: ThemeTokens.fontMd
        font.family: ThemeTokens.fontBody
        font.bold: true
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: ThemeTokens.radiusMd
        color: root.down ? (root.buttonType === "primary" ? ThemeTokens.colorAccentHover : ThemeTokens.colorBgOverlay)
            : root.hovered ? (root.buttonType === "primary" ? ThemeTokens.colorAccentHover : ThemeTokens.colorBgPanel)
            : (root.buttonType === "primary" ? ThemeTokens.colorAccent : ThemeTokens.colorBgSurface)
        border.width: 1
        border.color: root.buttonType !== "primary" ? ThemeTokens.colorBorder : "transparent"

        layer.enabled: elevated
        layer.effect: DropShadow {
            color: ThemeTokens.shadowColor
            radius: ThemeTokens.shadowBlurMid
            samples: 16
            blurRadius: 8
            opacity: ThemeTokens.shadowOpacityMid
            y: 4
        }
    }
}