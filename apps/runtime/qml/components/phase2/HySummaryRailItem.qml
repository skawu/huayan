pragma ComponentBehavior: Bound

import QtQuick
import "../../theme" as Theme

Rectangle {
    id: root

    property var tokens: Theme.HyDesignTokens {}
    property string label: ""
    property string value: ""
    property string unit: ""
    property color toneColor: tokens.colorAccent
    property bool selected: false

    implicitWidth: 120
    implicitHeight: 64
    radius: tokens.radiusMd
    color: selected ? tokens.colorBgPanelAlt : tokens.colorBgPanel
    border.width: tokens.borderThin
    border.color: selected ? toneColor : tokens.colorBorder

    Rectangle {
        id: indicator
        anchors.left: parent.left
        anchors.leftMargin: root.tokens.spaceSm
        anchors.verticalCenter: parent.verticalCenter
        width: 3
        height: parent.height - root.tokens.spaceLg
        radius: 2
        color: toneColor
    }

    Column {
        anchors.left: indicator.right
        anchors.leftMargin: root.tokens.spaceMd
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2

        Text {
            text: root.label
            color: root.tokens.colorTextSecondary
            font.pixelSize: root.tokens.fontXs
            elide: Text.ElideRight
        }

        Row {
            spacing: 4

            Text {
                text: root.value
                color: root.tokens.colorTextPrimary
                font.pixelSize: root.tokens.fontLg
                font.bold: true
                elide: Text.ElideRight
            }

            Text {
                visible: root.unit.length > 0
                text: root.unit
                color: root.tokens.colorTextSecondary
                font.pixelSize: root.tokens.fontXs
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 2
            }
        }
    }
}
