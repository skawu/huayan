pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: root
    Layout.preferredWidth: 280
    Layout.fillHeight: true
    color: HyPrototypeTheme.panel
    border.width: 1
    border.color: HyPrototypeTheme.border

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        Label {
            text: "字段识别"
            color: HyPrototypeTheme.ink
            font.pixelSize: 16
            font.bold: true
            font.family: HyPrototypeTheme.headingFont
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
                radius: HyPrototypeTheme.radiusSm
                color: hoverHandler.hovered ? Qt.lighter(HyPrototypeTheme.panelAlt, 1.15) : HyPrototypeTheme.panelAlt
                border.width: 1
                border.color: ok ? HyPrototypeTheme.border : HyPrototypeTheme.warning

                Text {
                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                    text: (ok ? "✓ " : "△ ") + label
                    color: ok ? HyPrototypeTheme.ink : HyPrototypeTheme.warning
                    font.pixelSize: 12
                    font.family: HyPrototypeTheme.bodyFont
                }

                Text {
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    text: value
                    color: HyPrototypeTheme.muted
                    font.pixelSize: 12
                    font.family: HyPrototypeTheme.monoFont
                }

                HoverHandler { id: hoverHandler }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 140
            radius: HyPrototypeTheme.radiusMd
            color: HyPrototypeTheme.panelAlt
            border.width: 1
            border.color: HyPrototypeTheme.border

            Text {
                anchors.fill: parent
                anchors.margins: 10
                text: "自动识别建议\n- 模板：皮带机模型\n- 创建设备：Belt101, Belt102, Belt103\n- 摄像头：Camera101-103\n- 通信：Modbus TCP"
                color: HyPrototypeTheme.muted
                font.pixelSize: 12
                font.family: HyPrototypeTheme.bodyFont
                wrapMode: Text.WordWrap
            }
        }

        Item { Layout.fillHeight: true }
    }
}
