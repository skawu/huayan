pragma ComponentBehavior: Bound

import QtQuick
import "../../theme" as Theme

Rectangle {
    id: root

    property var tokens: Theme.HyDesignTokens {}
    property list<var> tools: []
    property color toolbarColor: tokens.colorBgPanelAlt

    implicitHeight: 44
    color: toolbarColor
    radius: tokens.radiusMd
    border.width: tokens.borderThin
    border.color: tokens.colorBorderSoft

    Row {
        anchors.fill: parent
        anchors.leftMargin: root.tokens.spaceMd
        anchors.rightMargin: root.tokens.spaceMd
        spacing: root.tokens.spaceSm

        Repeater {
            model: root.tools

            delegate: Rectangle {
                id: toolItem
                required property var modelData

                property string label: modelData.label || ""
                property string iconPath: modelData.iconPath || ""
                property bool enabled: modelData.enabled !== false
                property bool active: modelData.active || false
                property color activeColor: modelData.activeColor || root.tokens.colorAccent

                implicitHeight: parent.height - root.tokens.spaceSm
                implicitWidth: label.length > 0 ? implicitHeight * 1.6 : implicitHeight
                radius: root.tokens.radiusSm
                color: active ? Qt.rgba(activeColor.r, activeColor.g, activeColor.b, 0.14) : "transparent"
                border.width: active ? 1 : 0
                border.color: activeColor
                opacity: enabled ? root.tokens.opacityNormal : root.tokens.opacityDisabled

                Text {
                    anchors.centerIn: parent
                    text: label
                    color: active ? activeColor : root.tokens.colorTextPrimary
                    font.pixelSize: root.tokens.fontSm
                    font.bold: active
                    elide: Text.ElideRight
                }

                MouseArea {
                    anchors.fill: parent
                    enabled: toolItem.enabled
                    onClicked: {
                        if (toolItem.modelData.onClicked) {
                            toolItem.modelData.onClicked()
                        }
                    }
                }
            }
        }
    }
}
