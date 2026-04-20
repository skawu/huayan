pragma ComponentBehavior: Bound

import QtQuick
import "../../theme" as Theme

HyPanelContainer {
    id: root

    property var tokens: Theme.HyDesignTokens {}
    property string title: ""
    property string subtitle: ""
    property color titleColor: tokens.colorTextPrimary
    property color subtitleColor: tokens.colorTextSecondary

    panelColor: tokens.colorBgPanel
    borderColor: tokens.colorBorderSoft
    cornerRadius: tokens.radiusMd

    Column {
        anchors.fill: parent
        anchors.margins: root.tokens.spaceLg
        spacing: root.tokens.spaceSm

        Text {
            text: root.title
            color: root.titleColor
            font.pixelSize: root.tokens.fontMd
            font.bold: true
            elide: Text.ElideRight
        }

        Text {
            text: root.subtitle
            color: root.subtitleColor
            font.pixelSize: root.tokens.fontSm
            wrapMode: Text.WordWrap
            maximumLineCount: 2
            elide: Text.ElideRight
        }
    }
}
