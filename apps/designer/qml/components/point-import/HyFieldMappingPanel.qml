pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id: root
    Layout.preferredWidth: 330
    Layout.fillHeight: true
    color: HyTokens.surfacePanel
    border.width: 1
    border.color: HyTokens.borderSubtle

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        Label {
            text: "字段映射"
            color: HyTokens.textPrimary
            font.pixelSize: 16
            font.bold: true
            font.family: HyTokens.fontFamily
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
            radius: HyTokens.radiusMd
            color: HyTokens.surfacePanelAlt
            border.width: 1
            border.color: HyTokens.borderSubtle

            Text {
                anchors.fill: parent
                anchors.margins: 10
                text: "导入结果报告\n✓ 可直接导入：124 条\n△ 需要确认：4 条\n✓ 创建设备实例：6 台\n✓ 创建趋势模板：8 条\n△ 报警阈值缺失：2 条"
                color: HyTokens.textSecondary
                font.pixelSize: 12
                font.family: HyTokens.fontFamily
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
        radius: HyTokens.radiusSm
        color: hoverHandler.hovered ? Qt.lighter(HyTokens.surfacePanelAlt, 1.15) : HyTokens.surfacePanelAlt
        border.width: 1
        border.color: HyTokens.borderSubtle

        Column {
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter

            Text {
                text: label
                color: HyTokens.textSecondary
                font.pixelSize: 10
                font.family: HyTokens.fontFamily
            }

            Text {
                text: value
                color: HyTokens.textPrimary
                font.pixelSize: 12
                font.bold: true
                font.family: HyTokens.fontCodeFamily
            }
        }

        HoverHandler { id: hoverHandler }
    }
}
