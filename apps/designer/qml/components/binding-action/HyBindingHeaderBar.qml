pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

import "../../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: headerBar
    Layout.fillWidth: true
    implicitHeight: 56
    color: HyTokens.surfacePanel
    border.width: 1
    border.color: HyTokens.borderSubtle

    property string currentObject: "1#皮带机图元 / BeltConveyorWidget"
    property string currentModel: "BeltConveyor"

    RowLayout {
        anchors.fill: parent
        anchors.margins: HyTokens.spaceMd + 2
        spacing: HyTokens.spaceSm + 2

        Label {
            text: "绑定与动作编辑器"
            color: HyTokens.textPrimary
            font.pixelSize: 20
            font.bold: true
            font.family: HyTokens.fontFamily
        }

        Label {
            text: "当前对象：" + headerBar.currentObject
            color: HyTokens.brandPrimaryHover
            font.pixelSize: 13
            font.family: HyTokens.fontCodeFamily
        }

        Item { Layout.fillWidth: true }

        ActionButton { text: "校验绑定" }
        ActionButton { text: "模拟执行" }
        ActionButton { text: "应用"; fill: HyTokens.brandPrimary; textColor: tokens.pageSurfaceDeep }
    }

    component ActionButton: Rectangle {
        property string text: ""
        property color fill: HyTokens.surfacePanelSoft
        property color textColor: HyTokens.textPrimary

        implicitWidth: 88
        implicitHeight: 32
        radius: HyTokens.radiusSm
        color: buttonHover.hovered ? Qt.lighter(fill, 1.15) : fill
        border.width: 1
        border.color: buttonHover.hovered ? HyTokens.brandPrimaryHover : HyTokens.borderSubtle
        Behavior on color { ColorAnimation { duration: 120 } }
        Behavior on border.color { ColorAnimation { duration: 120 } }

        HoverHandler { id: buttonHover }

        Text {
            anchors.centerIn: parent
            text: parent.text
            color: parent.textColor
            font.pixelSize: 12
            font.bold: true
            font.family: HyTokens.fontFamily
        }
    }
}
