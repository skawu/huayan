pragma ComponentBehavior: Bound

import QtQuick
import "../../theme" as Theme

Rectangle {
    id: root

    property var tokens: Theme.HyDesignTokens {}
    property string timeText: ""
    property string levelText: ""
    property string sourceText: ""
    property string messageText: ""
    property color levelColor: tokens.colorAccent
    property bool acknowledged: false

    implicitHeight: 40
    radius: tokens.radiusSm
    color: acknowledged ? "transparent" : tokens.colorBgPanelAlt
    border.width: 1
    border.color: tokens.colorBorderSoft

    Row {
        anchors.fill: parent
        anchors.leftMargin: root.tokens.spaceMd
        anchors.rightMargin: root.tokens.spaceMd
        spacing: root.tokens.spaceLg

        Text {
            anchors.verticalCenter: parent.verticalCenter
            width: 70
            text: root.timeText
            color: root.tokens.colorTextSecondary
            font.pixelSize: root.tokens.fontSm
            elide: Text.ElideRight
        }

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 4
            height: 20
            radius: 2
            color: levelColor
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            width: 60
            text: root.levelText
            color: levelColor
            font.pixelSize: root.tokens.fontSm
            font.bold: true
            elide: Text.ElideRight
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            width: 80
            text: root.sourceText
            color: root.tokens.colorTextPrimary
            font.pixelSize: root.tokens.fontSm
            elide: Text.ElideRight
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            Layout.fillWidth: true
            text: root.messageText
            color: root.tokens.colorTextSecondary
            font.pixelSize: root.tokens.fontSm
            elide: Text.ElideRight
        }
    }
}
