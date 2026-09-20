pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../../designer/qml/prototype"

import "../../theme" as Theme
Rectangle {
    property var tokens: Theme.HyDesignTokens {}
    id: root

    width: 460
    height: 86
    radius: HyPrototypeTheme.radiusLg
    color: HyPrototypeTheme.panel
    border.width: 1
    border.color: HyPrototypeTheme.border

    RowLayout {
        anchors.centerIn: parent
        spacing: 16

        ControlButton { label: "启动"; fill: HyPrototypeTheme.success }
        ControlButton { label: "停止"; fill: HyPrototypeTheme.danger }
        ControlButton { label: "复位"; fill: HyPrototypeTheme.info }
        ControlButton { label: "静音"; fill: tokens.pageTextDim }
    }

    component ControlButton: Rectangle {
        property string label: ""
        property color fill: HyPrototypeTheme.success

        width: 88
        height: 34
        radius: HyPrototypeTheme.radiusSm
        color: mouseArea.containsMouse ? Qt.lighter(fill, 1.15) : fill
        scale: mouseArea.containsMouse ? 1.06 : 1.0

        Behavior on color { ColorAnimation { duration: 100 } }
        Behavior on scale { NumberAnimation { duration: 80 } }

        Text {
            anchors.centerIn: parent
            text: parent.label
            color: tokens.pageSurfaceDeep
            font.pixelSize: 13
            font.bold: true
            font.family: HyPrototypeTheme.bodyFont
        }

        MouseArea {
            id: mouseArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
        }
    }
}
