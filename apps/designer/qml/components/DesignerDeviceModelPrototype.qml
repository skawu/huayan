pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    color: "#0b1320"
    property color panel: "#101a26"
    property color panelAlt: "#162332"
    property color panelSoft: "#1b2c3d"
    property color border: "#23425f"
    property color ink: "#e6f0fb"
    property color muted: "#8da5bf"
    property color accent: "#20c997"
    property color highlight: "#4eb2ff"
    property string headingFont: "Bahnschrift"
    property string bodyFont: "Segoe UI"
    property string monoFont: "Cascadia Mono"

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 50
            color: panel
            border.width: 1
            border.color: border
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                spacing: 10
                Label { text: "设备模型编辑器"; color: ink; font.pixelSize: 20; font.bold: true; font.family: headingFont }
                Label { text: "皮带机模型 / BeltConveyorModel"; color: highlight; font.pixelSize: 13; font.family: monoFont }
                Item { Layout.fillWidth: true }
                HeaderButton { text: "新建模型" }
                HeaderButton { text: "复制模板" }
                HeaderButton { text: "校验" }
                HeaderButton { text: "保存模型" }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8

            Rectangle {
                Layout.preferredWidth: 260
                Layout.fillHeight: true
                color: panel
                border.width: 1
                border.color: border
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 8
                    Label { text: "设备模型"; color: ink; font.pixelSize: 15; font.bold: true; font.family: headingFont }
                    TreeItem { level: 0; text: "通用设备模型"; active: false }
                    TreeItem { level: 1; text: "电机模型"; active: false }
                    TreeItem { level: 1; text: "水泵模型"; active: false }
                    TreeItem { level: 1; text: "阀门模型"; active: false }
                    TreeItem { level: 0; text: "煤矿运输系统"; active: false }
                    TreeItem { level: 1; text: "皮带机模型"; active: true }
                    TreeItem { level: 1; text: "转载点模型"; active: false }
                    TreeItem { level: 1; text: "煤仓模型"; active: false }
                    TreeItem { level: 1; text: "摄像头模型"; active: false }
                    Item { Layout.fillHeight: true }
                    Rectangle { Layout.fillWidth: true; implicitHeight: 72; radius: 8; color: panelAlt; border.width: 1; border.color: border
                        Column { anchors.fill: parent; anchors.margins: 10; spacing: 6
                            Text { text: "模板状态"; color: muted; font.pixelSize: 11; font.family: bodyFont }
                            Text { text: "字段 9 / 命令 3 / 报警 4"; color: ink; font.pixelSize: 13; font.bold: true; font.family: monoFont }
                        }
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 8

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 88
                    color: panel
                    border.width: 1
                    border.color: border
                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 18
                        SummaryCard { title: "模型名称"; value: "皮带机模型"; note: "BeltConveyor" }
                        SummaryCard { title: "模型类型"; value: "输送设备"; note: "工业设备" }
                        SummaryCard { title: "默认通信"; value: "Modbus TCP"; note: "可映射 MQTT" }
                        SummaryCard { title: "默认画面"; value: "皮带机图元"; note: "含状态色规则" }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 34
                    color: panelAlt
                    border.width: 1
                    border.color: border
                    Row { anchors.verticalCenter: parent.verticalCenter; anchors.left: parent.left; anchors.leftMargin: 8; spacing: 6
                        TabLabel { text: "基本信息"; active: false }
                        TabLabel { text: "属性定义"; active: true }
                        TabLabel { text: "命令"; active: false }
                        TabLabel { text: "报警模板"; active: false }
                        TabLabel { text: "趋势模板"; active: false }
                        TabLabel { text: "默认画面"; active: false }
                        TabLabel { text: "通信映射"; active: false }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: panel
                    border.width: 1
                    border.color: border
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 10
                        spacing: 6
                        TableHeader { }
                        ModelFieldRow { name: "runState"; display: "运行状态"; type: "bool"; rw: "R"; unit: ""; def: "false"; requiredText: "是"; active: false }
                        ModelFieldRow { name: "faultState"; display: "故障状态"; type: "bool"; rw: "R"; unit: ""; def: "false"; requiredText: "是"; active: false }
                        ModelFieldRow { name: "emergencyStop"; display: "急停状态"; type: "bool"; rw: "R"; unit: ""; def: "false"; requiredText: "是"; active: false }
                        ModelFieldRow { name: "beltSpeed"; display: "带速"; type: "double"; rw: "R"; unit: "m/s"; def: "0.00"; requiredText: "是"; active: true }
                        ModelFieldRow { name: "motorCurrent"; display: "电流"; type: "double"; rw: "R"; unit: "A"; def: "0.0"; requiredText: "是"; active: false }
                        ModelFieldRow { name: "bearingTemp"; display: "温度"; type: "double"; rw: "R"; unit: "℃"; def: "25"; requiredText: "否"; active: false }
                        ModelFieldRow { name: "startCommand"; display: "启动命令"; type: "bool"; rw: "W"; unit: ""; def: "false"; requiredText: "是"; active: false }
                        ModelFieldRow { name: "stopCommand"; display: "停止命令"; type: "bool"; rw: "W"; unit: ""; def: "false"; requiredText: "是"; active: false }
                        ModelFieldRow { name: "resetCommand"; display: "复位命令"; type: "bool"; rw: "W"; unit: ""; def: "false"; requiredText: "否"; active: false }
                        Item { Layout.fillHeight: true }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    implicitHeight: 122
                    spacing: 8
                    TemplatePanel { title: "报警模板"; items: "跑偏报警\n打滑报警\n堆煤报警\n过载报警" }
                    TemplatePanel { title: "趋势模板"; items: "带速趋势\n电流趋势\n温度趋势\n负载趋势" }
                    TemplatePanel { title: "通信映射建议"; items: "Modbus: 40001-40009\nMQTT: belt/{id}/state\nOPC UA: /Device/Belt" }
                }
            }

            Rectangle {
                Layout.preferredWidth: 310
                Layout.fillHeight: true
                color: panel
                border.width: 1
                border.color: border
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 10
                    Label { text: "字段 Inspector"; color: ink; font.pixelSize: 16; font.bold: true; font.family: headingFont }
                    Label { text: "当前字段：beltSpeed / 带速"; color: highlight; font.pixelSize: 12; font.family: monoFont }
                    InspectLine { label: "数据类型"; value: "double" }
                    InspectLine { label: "单位"; value: "m/s" }
                    InspectLine { label: "范围"; value: "0.00 - 5.00" }
                    InspectLine { label: "默认值"; value: "0.00" }
                    InspectLine { label: "读写"; value: "只读" }
                    InspectLine { label: "绑定建议"; value: "图元.速度文本" }
                    InspectLine { label: "颜色规则"; value: "运行=绿色 停止=灰色" }
                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 130; radius: 8; color: panelAlt; border.width: 1; border.color: border
                        Text { anchors.fill: parent; anchors.margins: 10; text: "校验规则\n- 必须绑定通信地址\n- 小数位 2 位\n- 越上限触发报警模板\n- 可加入趋势采样"; color: muted; font.pixelSize: 12; font.family: bodyFont; wrapMode: Text.WordWrap }
                    }
                    Item { Layout.fillHeight: true }
                }
            }
        }
    }

    component HeaderButton: Rectangle { property string text: ""; implicitWidth: 86; implicitHeight: 30; radius: 5; color: panelSoft; border.width: 1; border.color: border; Text { anchors.centerIn: parent; text: parent.text; color: ink; font.pixelSize: 12; font.bold: true; font.family: bodyFont } }
    component TabLabel: Rectangle { property bool active: false; property string text: ""; width: Math.max(82, label.implicitWidth + 22); height: 26; radius: 4; color: active ? panelSoft : "transparent"; border.width: active ? 1 : 0; border.color: highlight; Text { id: label; anchors.centerIn: parent; text: parent.text; color: parent.active ? ink : muted; font.pixelSize: 12; font.bold: parent.active; font.family: bodyFont } }
    component TreeItem: Rectangle { property int level: 0; property string text: ""; property bool active: false; Layout.fillWidth: true; implicitHeight: 28; radius: 5; color: active ? panelSoft : "transparent"; border.width: active ? 1 : 0; border.color: highlight; Text { x: 8 + level * 18; anchors.verticalCenter: parent.verticalCenter; text: (level === 0 ? "▸ " : "  └ ") + parent.text; color: active ? ink : muted; font.pixelSize: 12; font.bold: active; font.family: bodyFont } }
    component SummaryCard: Rectangle { property string title: ""; property string value: ""; property string note: ""; Layout.fillWidth: true; Layout.fillHeight: true; radius: 8; color: panelAlt; border.width: 1; border.color: border; Column { anchors.fill: parent; anchors.margins: 10; spacing: 4; Text { text: title; color: muted; font.pixelSize: 11; font.family: bodyFont } Text { text: value; color: ink; font.pixelSize: 15; font.bold: true; font.family: headingFont } Text { text: note; color: highlight; font.pixelSize: 11; font.family: monoFont } } }
    component TableHeader: Rectangle { Layout.fillWidth: true; implicitHeight: 30; color: "#0d1a25"; border.width: 1; border.color: border; Row { anchors.fill: parent; anchors.leftMargin: 10; spacing: 0; HeaderCell { text: "字段名"; w: 150 } HeaderCell { text: "显示名称"; w: 130 } HeaderCell { text: "数据类型"; w: 95 } HeaderCell { text: "读写"; w: 70 } HeaderCell { text: "单位"; w: 70 } HeaderCell { text: "默认值"; w: 90 } HeaderCell { text: "必填"; w: 70 } } }
    component HeaderCell: Text { property int w: 80; width: w; text: ""; color: muted; font.pixelSize: 11; font.bold: true; font.family: bodyFont; verticalAlignment: Text.AlignVCenter }
    component ModelFieldRow: Rectangle { property string name; property string display; property string type; property string rw; property string unit; property string def; property string requiredText; property bool active: false; Layout.fillWidth: true; implicitHeight: 32; color: active ? "#153a54" : "#0f1b27"; border.width: 1; border.color: active ? highlight : "#1e3448"; Row { anchors.fill: parent; anchors.leftMargin: 10; spacing: 0; Cell { text: name; w: 150; mono: true } Cell { text: display; w: 130 } Cell { text: type; w: 95; mono: true } Cell { text: rw; w: 70; mono: true } Cell { text: unit.length > 0 ? unit : "-"; w: 70; mono: true } Cell { text: def; w: 90; mono: true } Cell { text: requiredText; w: 70 } } }
    component Cell: Text { property int w: 80; property bool mono: false; width: w; color: ink; text: ""; font.pixelSize: 12; font.family: mono ? root.monoFont : root.bodyFont; verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight }
    component TemplatePanel: Rectangle { property string title: ""; property string items: ""; Layout.fillWidth: true; Layout.fillHeight: true; radius: 8; color: panel; border.width: 1; border.color: border; Column { anchors.fill: parent; anchors.margins: 10; spacing: 6; Text { text: title; color: ink; font.pixelSize: 14; font.bold: true; font.family: headingFont } Text { text: items; color: muted; font.pixelSize: 12; font.family: bodyFont; lineHeight: 1.2 } } }
    component InspectLine: Rectangle { property string label: ""; property string value: ""; Layout.fillWidth: true; implicitHeight: 30; color: "transparent"; RowLayout { anchors.fill: parent; Label { text: label; color: muted; font.pixelSize: 12; Layout.preferredWidth: 86; font.family: bodyFont } Label { text: value; color: ink; font.pixelSize: 12; Layout.fillWidth: true; font.family: monoFont } } }
}
