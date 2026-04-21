pragma ComponentBehavior: Bound

import QtQuick
import "../../theme" as Theme

HyPanelContainer {
    id: root

    property var tokens: Theme.HyDesignTokens {}
    property string title: ""
    property string subtitle: ""
    property string actionLabel: ""
    property color titleColor: tokens.colorTextPrimary
    property color subtitleColor: tokens.colorTextSecondary
    property color actionColor: tokens.colorAccent

    panelColor: tokens.colorBgPanel
    borderColor: tokens.colorBorderSoft
    cornerRadius: tokens.radiusMd

    implicitHeight: 52

    Row {
        anchors.fill: parent
        anchors.leftMargin: root.tokens.spaceLg
        anchors.rightMargin: root.tokens.spaceLg
        anchors.verticalCenter: parent.verticalCenter
        spacing: root.tokens.spaceMd

        Column {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2

            Text {
                text: root.title
                color: root.titleColor
                font.pixelSize: root.tokens.fontMd
                font.bold: true
                elide: Text.ElideRight
            }

            Text {
                visible: root.subtitle.length > 0
                text: root.subtitle
                color: root.subtitleColor
                font.pixelSize: root.tokens.fontXs
                elide: Text.ElideRight
            }
        }

        Item { Layout.fillWidth: true }

        Text {
            visible: root.actionLabel.length > 0
            anchors.verticalCenter: parent.verticalCenter
            text: root.actionLabel
            color: root.actionColor
            font.pixelSize: root.tokens.fontSm
            font.bold: true
        }
    }
}
