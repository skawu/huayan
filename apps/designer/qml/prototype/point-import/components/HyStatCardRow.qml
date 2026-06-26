pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import "../.."

RowLayout {
    id: root
    Layout.fillWidth: true
    implicitHeight: 96
    spacing: 8

    StatCard { title: "导入点位"; value: "128"; note: "Excel 行数" }
    StatCard { title: "识别设备"; value: "6"; note: "皮带机 / 泵 / 摄像头" }
    StatCard { title: "自动匹配"; value: "124"; note: "匹配率 96.8%" }
    StatCard { title: "未匹配"; value: "4"; note: "需人工处理"; warning: true }

    component StatCard: Rectangle {
        property string title
        property string value
        property string note
        property bool warning: false

        Layout.fillWidth: true
        Layout.fillHeight: true
        radius: HyPrototypeTheme.radiusMd
        color: hoverHandler.hovered ? HyPrototypeTheme.panelAlt : HyPrototypeTheme.panel
        border.width: 1
        border.color: warning ? HyPrototypeTheme.warning : HyPrototypeTheme.border

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 5

            Text {
                text: title
                color: HyPrototypeTheme.muted
                font.pixelSize: 12
                font.family: HyPrototypeTheme.bodyFont
            }

            Text {
                text: value
                color: warning ? HyPrototypeTheme.warning : HyPrototypeTheme.ink
                font.pixelSize: 26
                font.bold: true
                font.family: HyPrototypeTheme.monoFont
            }

            Text {
                text: note
                color: HyPrototypeTheme.highlight
                font.pixelSize: 11
                font.family: HyPrototypeTheme.bodyFont
            }
        }

        HoverHandler { id: hoverHandler }
    }
}
