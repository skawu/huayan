pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: root
    Layout.fillWidth: true
    implicitHeight: 56
    color: HyPrototypeTheme.panel
    border.width: 1
    border.color: HyPrototypeTheme.border

    RowLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        Label {
            text: "点表导入与字段映射"
            color: HyPrototypeTheme.ink
            font.pixelSize: 20
            font.bold: true
            font.family: HyPrototypeTheme.headingFont
        }

        Rectangle {
            Layout.preferredWidth: 260
            Layout.preferredHeight: 30
            radius: HyPrototypeTheme.radiusSm
            color: "#0e1b27"
            border.width: 1
            border.color: HyPrototypeTheme.border
            Text {
                anchors.centerIn: parent
                text: "belt_points_v1.xlsx"
                color: HyPrototypeTheme.highlight
                font.pixelSize: 12
                font.family: HyPrototypeTheme.monoFont
            }
        }

        Item { Layout.fillWidth: true }

        ActionBtn { text: "选择文件" }
        ActionBtn { text: "重新识别" }
        ActionBtn { text: "导入"; fill: HyPrototypeTheme.accent; textColor: "#061018" }
    }

    component ActionBtn: Rectangle {
        property string text: ""
        property color fill: HyPrototypeTheme.panelSoft
        property color textColor: HyPrototypeTheme.ink
        implicitWidth: 86
        implicitHeight: 32
        radius: HyPrototypeTheme.radiusSm
        color: hoverHandler.hovered ? Qt.lighter(fill, 1.2) : fill
        border.width: 1
        border.color: HyPrototypeTheme.border

        Text {
            anchors.centerIn: parent
            text: parent.text
            color: parent.textColor
            font.pixelSize: 12
            font.bold: true
            font.family: HyPrototypeTheme.bodyFont
        }

        HoverHandler { id: hoverHandler }
    }
}
