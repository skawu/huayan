pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"

Rectangle {
    id: root

    property string label: "执行"
    property string text: label
    property string hint: "点击触发动作"
    property string statusText: ""
    property string actionId: ""
    property string actionName: ""
    property bool disabled: false
    property color accentColor: HyThemeTokens.pageAccentCyan
    property color panelColor: HyThemeTokens.colorBgSurface
    property color lineColor: HyThemeTokens.pageSurfacePanelRaised
    property color textColor: HyThemeTokens.pageTextPrimary
    property color mutedTextColor: HyThemeTokens.pageTextMuted
    property color disabledColor: HyThemeTokens.colorBorder
    property color hoverColor: HyThemeTokens.colorBorderSoft
    property color pressedColor: HyThemeTokens.pageSurfacePanelRaised

    signal actionTriggered()

    radius: 12
    color: mouseArea.pressed ? pressedColor : (mouseArea.containsMouse && !disabled ? hoverColor : panelColor)
    border.width: 1
    border.color: disabled ? disabledColor : lineColor
    opacity: disabled ? 0.7 : 1.0

    Column {
        anchors.centerIn: parent
        spacing: 3

        Text {
            text: root.label
            color: root.textColor
            font.pixelSize: 14
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
        }

        Text {
            visible: root.hint.length > 0
            text: root.hint
            color: root.mutedTextColor
            font.pixelSize: 11
            horizontalAlignment: Text.AlignHCenter
        }

        Text {
            visible: root.statusText.length > 0
            text: root.statusText
            color: root.mutedTextColor
            font.pixelSize: 10
            horizontalAlignment: Text.AlignHCenter
        }

        Text {
            visible: root.actionName.length > 0
            text: root.actionName
            color: root.mutedTextColor
            font.pixelSize: 10
            horizontalAlignment: Text.AlignHCenter
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 4
        radius: 4
        color: root.disabled ? root.disabledColor : root.accentColor
        opacity: root.disabled ? 0.5 : 0.9
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        enabled: !root.disabled
        onClicked: root.actionTriggered()
    }
}
