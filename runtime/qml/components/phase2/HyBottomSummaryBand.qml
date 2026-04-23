pragma ComponentBehavior: Bound

import QtQuick
import "../base"
import "../../theme" as Theme

HyPanelContainer {
    id: root

    property var tokens: Theme.HyDesignTokens {}
    property list<var> items: []

    panelColor: tokens.colorBgPanelAlt
    borderColor: tokens.colorBorderSoft
    cornerRadius: tokens.radiusLg

    implicitHeight: 72

    Row {
        anchors.fill: parent
        anchors.leftMargin: root.tokens.spaceLg
        anchors.rightMargin: root.tokens.spaceLg
        anchors.verticalCenter: parent.verticalCenter
        spacing: 0

        Repeater {
            model: root.items

            delegate: Rectangle {
                id: itemRoot
                required property var modelData

                property string label: modelData.label || ""
                property string value: modelData.value || ""
                property string unit: modelData.unit || ""
                property color toneColor: modelData.toneColor || root.tokens.colorAccent

                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 140
                color: "transparent"

                Column {
                    anchors.centerIn: parent
                    spacing: 4

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: itemRoot.label
                        color: root.tokens.colorTextSecondary
                        font.pixelSize: root.tokens.fontXs
                    }

                    Row {
                        anchors.horizontalCenter: parent.horizontalCenter
                        spacing: 3

                        Text {
                            text: itemRoot.value
                            color: itemRoot.toneColor
                            font.pixelSize: root.tokens.fontXl
                            font.bold: true
                        }

                        Text {
                            visible: itemRoot.unit.length > 0
                            text: itemRoot.unit
                            color: root.tokens.colorTextSecondary
                            font.pixelSize: root.tokens.fontXs
                            anchors.bottom: parent.bottom
                            anchors.bottomMargin: 3
                        }
                    }
                }

                Rectangle {
                    visible: index < root.items.length - 1
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    width: 1
                    height: parent.height - root.tokens.spaceLg
                    color: root.tokens.colorBorderSoft
                }
            }
        }
    }
}
