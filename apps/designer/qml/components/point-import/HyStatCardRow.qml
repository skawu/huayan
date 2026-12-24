pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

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
        radius: HyTokens.radiusMd
        color: hoverHandler.hovered ? HyTokens.surfacePanelAlt : HyTokens.surfacePanel
        border.width: 1
        border.color: warning ? HyTokens.stateWarning : HyTokens.borderSubtle

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 5

            Text {
                text: title
                color: HyTokens.textSecondary
                font.pixelSize: 12
                font.family: HyTokens.fontFamily
            }

            Text {
                text: value
                color: warning ? HyTokens.stateWarning : HyTokens.textPrimary
                font.pixelSize: 26
                font.bold: true
                font.family: HyTokens.fontCodeFamily
            }

            Text {
                text: note
                color: HyTokens.brandPrimaryHover
                font.pixelSize: 11
                font.family: HyTokens.fontFamily
            }
        }

        HoverHandler { id: hoverHandler }
    }
}
