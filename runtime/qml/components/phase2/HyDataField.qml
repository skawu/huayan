pragma ComponentBehavior: Bound

import QtQuick
import "../base"
import "../../theme" as Theme

HyPanelContainer {
    id: root

    property var tokens: Theme.HyDesignTokens {}
    property string fieldLabel: ""
    property string fieldValue: ""
    property string fieldUnit: ""
    property color valueColor: tokens.colorTextPrimary
    property bool inline: false

    panelColor: tokens.colorBgPanel
    borderColor: tokens.colorBorderSoft
    cornerRadius: tokens.radiusMd

    implicitHeight: inline ? 36 : 56

    Row {
        anchors.fill: parent
        anchors.leftMargin: root.tokens.spaceMd
        anchors.rightMargin: root.tokens.spaceMd
        anchors.verticalCenter: parent.verticalCenter
        spacing: root.tokens.spaceSm

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: root.fieldLabel
            color: root.tokens.colorTextSecondary
            font.pixelSize: root.tokens.fontSm
            elide: Text.ElideRight
            width: root.inline ? 80 : parent.width * 0.35
        }

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 1
            height: parent.height - root.tokens.spaceLg
            color: root.tokens.colorBorderSoft
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: root.fieldValue
            color: root.valueColor
            font.pixelSize: root.tokens.fontMd
            font.bold: true
            elide: Text.ElideRight
            Layout.fillWidth: true
        }

        Text {
            visible: root.fieldUnit.length > 0
            anchors.verticalCenter: parent.verticalCenter
            text: root.fieldUnit
            color: root.tokens.colorTextSecondary
            font.pixelSize: root.tokens.fontXs
        }
    }
}
