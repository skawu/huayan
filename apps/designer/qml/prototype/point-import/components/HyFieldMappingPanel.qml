pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: root
    Layout.preferredWidth: 330
    Layout.fillHeight: true
    color: HyPrototypeTheme.panel
    border.width: 1
    border.color: HyPrototypeTheme.border

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        Label {
            text: "字段映射"
            color: HyPrototypeTheme.ink
            font.pixelSize: 16
            font.bold: true
            font.family: HyPrototypeTheme.headingFont
        }

        Repeater {
            model: ListModel {
                ListElement { label: "Excel: 设备编号"; value: "Huayan: deviceId" }
                ListElement { label: "Excel: 点位名称"; value: "Huayan: tagName" }
                ListElement { label: "Excel: 描述"; value: "Huayan: displayName" }
                ListElement { label: "Excel: 数据类型"; value: "Huayan: valueType" }
                ListElement { label: "Excel: 地址"; value: "Huayan: sourceAddress" }
                ListElement { label: "Excel: 报警规则"; value: "Huayan: alarmTemplate" }
            }

            delegate: MapRow {
                required property string label
                required property string value
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 126
            radius: HyPrototypeTheme.radiusMd
            color: HyPrototypeTheme.panelAlt
            border.width: 1
            border.color: HyPrototypeTheme.border

            Text {
                anchors.fill: parent
                anchors.margins: 10
                text: "导入结果报告\n✓ 可直接导入：124 条\n△ 需要确认：4 条\n✓ 创建设备实例：6 台\n✓ 创建趋势模板：8 条\n△ 报警阈值缺失：2 条"
                color: HyPrototypeTheme.muted
                font.pixelSize: 12
                font.family: HyPrototypeTheme.bodyFont
                wrapMode: Text.WordWrap
            }
        }

        Item { Layout.fillHeight: true }
    }

    component MapRow: Rectangle {
        property string label: ""
        property string value: ""

        Layout.fillWidth: true
        implicitHeight: 34
        radius: HyPrototypeTheme.radiusSm
        color: hoverHandler.hovered ? Qt.lighter(HyPrototypeTheme.panelAlt, 1.15) : HyPrototypeTheme.panelAlt
        border.width: 1
        border.color: HyPrototypeTheme.border

        Column {
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter

            Text {
                text: label
                color: HyPrototypeTheme.muted
                font.pixelSize: 10
                font.family: HyPrototypeTheme.bodyFont
            }

            Text {
                text: value
                color: HyPrototypeTheme.ink
                font.pixelSize: 12
                font.bold: true
                font.family: HyPrototypeTheme.monoFont
            }
        }

        HoverHandler { id: hoverHandler }
    }
}
