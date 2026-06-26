pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: root

    property string fieldName: "beltSpeed"
    property string fieldDisplay: "带速"

    color: HyPrototypeTheme.panel
    border.width: 1
    border.color: HyPrototypeTheme.border

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        Label {
            text: "字段 Inspector"
            color: HyPrototypeTheme.ink
            font.pixelSize: 16
            font.bold: true
            font.family: HyPrototypeTheme.headingFont
        }

        Label {
            text: "当前字段：" + root.fieldName + " / " + root.fieldDisplay
            color: HyPrototypeTheme.highlight
            font.pixelSize: 12
            font.family: HyPrototypeTheme.monoFont
        }

        InspectRow { label: "数据类型"; value: "double" }
        InspectRow { label: "单位"; value: "m/s" }
        InspectRow { label: "范围"; value: "0.00 - 5.00" }
        InspectRow { label: "默认值"; value: "0.00" }
        InspectRow { label: "读写"; value: "只读" }
        InspectRow { label: "绑定建议"; value: "图元.速度文本" }
        InspectRow { label: "颜色规则"; value: "运行=绿色 停止=灰色" }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 130
            radius: 8
            color: HyPrototypeTheme.panelAlt
            border.width: 1
            border.color: HyPrototypeTheme.border
            Text {
                anchors.fill: parent
                anchors.margins: 10
                text: "校验规则\n- 必须绑定通信地址\n- 小数位 2 位\n- 越上限触发报警模板\n- 可加入趋势采样"
                color: HyPrototypeTheme.muted
                font.pixelSize: 12
                font.family: HyPrototypeTheme.bodyFont
                wrapMode: Text.WordWrap
            }
        }

        Item { Layout.fillHeight: true }
    }

    component InspectRow: Rectangle {
        property string label: ""
        property string value: ""
        Layout.fillWidth: true
        implicitHeight: 30
        color: "transparent"
        RowLayout {
            anchors.fill: parent
            Label { text: parent.parent.label; color: HyPrototypeTheme.muted; font.pixelSize: 12; Layout.preferredWidth: 86; font.family: HyPrototypeTheme.bodyFont }
            Label { text: parent.parent.value; color: HyPrototypeTheme.ink; font.pixelSize: 12; Layout.fillWidth: true; font.family: HyPrototypeTheme.monoFont }
        }
    }
}
