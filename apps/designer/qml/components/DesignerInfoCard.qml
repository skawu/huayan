pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import "../../../apps/common/qml/theme" as SharedTokens

Rectangle {
    id: root

    property var tokens: SharedTokens.HySharedDesignTokens {}
    property string title: ""
    property string body: ""
    property color inkColor: tokens.colorTextPrimary
    property color mutedInkColor: tokens.colorTextSecondary
    property color panelColor: tokens.colorBgPanel
    property color borderColor: tokens.colorBorderSoft

    Layout.fillWidth: true
    implicitHeight: 64
    radius: tokens.radiusMd
    color: panelColor
    border.width: tokens.borderThin
    border.color: borderColor

    Column {
        anchors.fill: parent
        anchors.margins: root.tokens.spaceSm
        spacing: 3

        Text {
            text: root.title
            color: root.inkColor
            font.pixelSize: root.tokens.fontSm
            font.bold: true
        }

        Text {
            text: root.body
            color: root.mutedInkColor
            font.pixelSize: root.tokens.fontXs
            wrapMode: Text.WordWrap
            width: parent.width
        }
    }
}
