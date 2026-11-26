pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id: root
    Layout.preferredWidth: 280
    Layout.fillHeight: true
    color: HyTokens.surfacePanel
    border.width: 1
    border.color: HyTokens.borderSubtle

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        Label {
            text: "字段识别"
            color: HyTokens.textPrimary
            font.pixelSize: 16
            font.bold: true
            font.family: HyTokens.fontFamily
        }

        Repeater {
            model: ListModel {
                ListElement { label: "设备编号"; value: "device_id"; ok: true }
                ListElement { label: "变量名"; value: "tag_name"; ok: true }
                ListElement { label: "数据类型"; value: "data_type"; ok: true }
                ListElement { label: "协议"; value: "protocol"; ok: true }
                ListElement { label: "地址/Topic"; value: "address"; ok: true }
                ListElement { label: "单位"; value: "unit"; ok: true }
                ListElement { label: "上下限"; value: "alarm_limit"; ok: false }
            }

            delegate: Rectangle {
                required property string label
                required property string value
                required property bool ok

                Layout.fillWidth: true
                implicitHeight: 30
                radius: HyTokens.radiusSm
                color: hoverHandler.hovered ? Qt.lighter(HyTokens.surfacePanelAlt, 1.15) : HyTokens.surfacePanelAlt
                border.width: 1
                border.color: ok ? HyTokens.borderSubtle : HyTokens.stateWarning

                Text {
                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                    text: (ok ? "✓ " : "△ ") + label
                    color: ok ? HyTokens.textPrimary : HyTokens.stateWarning
                    font.pixelSize: 12
                    font.family: HyTokens.fontFamily
                }

                Text {
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    text: value
                    color: HyTokens.textSecondary
                    font.pixelSize: 12
                    font.family: HyTokens.fontCodeFamily
                }

                HoverHandler { id: hoverHandler }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 140
            radius: HyTokens.radiusMd
            color: HyTokens.surfacePanelAlt
            border.width: 1
            border.color: HyTokens.borderSubtle

            Text {
                anchors.fill: parent
                anchors.margins: 10
                text: "自动识别建议\n- 模板：皮带机模型\n- 创建设备：Belt101, Belt102, Belt103\n- 摄像头：Camera101-103\n- 通信：Modbus TCP"
                color: HyTokens.textSecondary
                font.pixelSize: 12
                font.family: HyTokens.fontFamily
                wrapMode: Text.WordWrap
            }
        }

        Item { Layout.fillHeight: true }
    }
}
