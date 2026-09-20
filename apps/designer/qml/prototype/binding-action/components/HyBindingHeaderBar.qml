pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

import "../../../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: headerBar
    Layout.fillWidth: true
    implicitHeight: 56
    color: HyPrototypeTheme.panel
    border.width: 1
    border.color: HyPrototypeTheme.border

    property string currentObject: "1#皮带机图元 / BeltConveyorWidget"
    property string currentModel: "BeltConveyor"

    RowLayout {
        anchors.fill: parent
        anchors.margins: HyPrototypeTheme.marginPage + 2
        spacing: HyPrototypeTheme.spacingSm + 2

        Label {
            text: "绑定与动作编辑器"
            color: HyPrototypeTheme.ink
            font.pixelSize: 20
            font.bold: true
            font.family: HyPrototypeTheme.headingFont
        }

        Label {
            text: "当前对象：" + headerBar.currentObject
            color: HyPrototypeTheme.highlight
            font.pixelSize: 13
            font.family: HyPrototypeTheme.monoFont
        }

        Item { Layout.fillWidth: true }

        ActionButton { text: "校验绑定" }
        ActionButton { text: "模拟执行" }
        ActionButton { text: "应用"; fill: HyPrototypeTheme.accent; textColor: tokens.pageSurfaceDeep }
    }

    component ActionButton: Rectangle {
        property string text: ""
        property color fill: HyPrototypeTheme.panelSoft
        property color textColor: HyPrototypeTheme.ink

        implicitWidth: 88
        implicitHeight: 32
        radius: HyPrototypeTheme.radiusSm
        color: buttonHover.hovered ? Qt.lighter(fill, 1.15) : fill
        border.width: 1
        border.color: buttonHover.hovered ? HyPrototypeTheme.highlight : HyPrototypeTheme.border
        Behavior on color { ColorAnimation { duration: 120 } }
        Behavior on border.color { ColorAnimation { duration: 120 } }

        HoverHandler { id: buttonHover }

        Text {
            anchors.centerIn: parent
            text: parent.text
            color: parent.textColor
            font.pixelSize: 12
            font.bold: true
            font.family: HyPrototypeTheme.bodyFont
        }
    }
}
