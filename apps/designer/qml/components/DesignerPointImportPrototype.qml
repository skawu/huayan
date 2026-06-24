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
            implicitHeight: 56
            color: panel
            border.width: 1
            border.color: border
            RowLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 10
                Label { text: "点表导入与字段映射"; color: ink; font.pixelSize: 20; font.bold: true; font.family: headingFont }
                Rectangle { Layout.preferredWidth: 260; Layout.preferredHeight: 30; radius: 5; color: "#0e1b27"; border.width: 1; border.color: border; Text { anchors.centerIn: parent; text: "belt_points_v1.xlsx"; color: highlight; font.pixelSize: 12; font.family: monoFont } }
                Item { Layout.fillWidth: true }
                ActionButton { text: "选择文件" }
                ActionButton { text: "重新识别" }
                ActionButton { text: "导入"; fill: accent; textColor: "#061018" }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            implicitHeight: 96
            spacing: 8
            StatCard { title: "导入点位"; value: "128"; note: "Excel 行数" }
            StatCard { title: "识别设备"; value: "6"; note: "皮带机 / 泵 / 摄像头" }
            StatCard { title: "自动匹配"; value: "124"; note: "匹配率 96.8%" }
            StatCard { title: "未匹配"; value: "4"; note: "需人工处理"; warning: true }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8

            Rectangle {
                Layout.preferredWidth: 280
                Layout.fillHeight: true
                color: panel
                border.width: 1
                border.color: border
                ColumnLayout { anchors.fill: parent; anchors.margins: 10; spacing: 8
                    Label { text: "字段识别"; color: ink; font.pixelSize: 16; font.bold: true; font.family: headingFont }
                    RecognizeRow { label: "设备编号"; value: "device_id"; ok: true }
                    RecognizeRow { label: "变量名"; value: "tag_name"; ok: true }
                    RecognizeRow { label: "数据类型"; value: "data_type"; ok: true }
                    RecognizeRow { label: "协议"; value: "protocol"; ok: true }
                    RecognizeRow { label: "地址/Topic"; value: "address"; ok: true }
                    RecognizeRow { label: "单位"; value: "unit"; ok: true }
                    RecognizeRow { label: "上下限"; value: "alarm_limit"; ok: false }
                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 140; radius: 8; color: panelAlt; border.width: 1; border.color: border
                        Text { anchors.fill: parent; anchors.margins: 10; text: "自动识别建议\n- 模板：皮带机模型\n- 创建设备：Belt101, Belt102, Belt103\n- 摄像头：Camera101-103\n- 通信：Modbus TCP"; color: muted; font.pixelSize: 12; font.family: bodyFont; wrapMode: Text.WordWrap }
                    }
                    Item { Layout.fillHeight: true }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: panel
                border.width: 1
                border.color: border
                ColumnLayout { anchors.fill: parent; anchors.margins: 10; spacing: 6
                    Label { text: "数据预览"; color: ink; font.pixelSize: 16; font.bold: true; font.family: headingFont }
                    HeaderRow {}
                    PointRow { device: "Belt101"; name: "runState"; desc: "1#皮带运行状态"; type: "bool"; proto: "Modbus"; addr: "40001"; unit: "-"; rw: "R"; alarm: "无"; active: true }
                    PointRow { device: "Belt101"; name: "beltSpeed"; desc: "1#皮带带速"; type: "double"; proto: "Modbus"; addr: "40002"; unit: "m/s"; rw: "R"; alarm: "高高限" }
                    PointRow { device: "Belt101"; name: "motorCurrent"; desc: "1#皮带电流"; type: "double"; proto: "Modbus"; addr: "40003"; unit: "A"; rw: "R"; alarm: "高限" }
                    PointRow { device: "Belt102"; name: "faultState"; desc: "2#皮带故障"; type: "bool"; proto: "Modbus"; addr: "40011"; unit: "-"; rw: "R"; alarm: "触发" }
                    PointRow { device: "Pump201"; name: "pressure"; desc: "水泵压力"; type: "double"; proto: "MQTT"; addr: "pump/201/p"; unit: "MPa"; rw: "R"; alarm: "低限" }
                    PointRow { device: "Camera301"; name: "online"; desc: "摄像头在线"; type: "bool"; proto: "MQTT"; addr: "cam/301/on"; unit: "-"; rw: "R"; alarm: "离线" }
                    Item { Layout.fillHeight: true }
                }
            }

            Rectangle {
                Layout.preferredWidth: 330
                Layout.fillHeight: true
                color: panel
                border.width: 1
                border.color: border
                ColumnLayout { anchors.fill: parent; anchors.margins: 10; spacing: 8
                    Label { text: "字段映射"; color: ink; font.pixelSize: 16; font.bold: true; font.family: headingFont }
                    MapRow { label: "Excel: 设备编号"; value: "Huayan: deviceId" }
                    MapRow { label: "Excel: 点位名称"; value: "Huayan: tagName" }
                    MapRow { label: "Excel: 描述"; value: "Huayan: displayName" }
                    MapRow { label: "Excel: 数据类型"; value: "Huayan: valueType" }
                    MapRow { label: "Excel: 地址"; value: "Huayan: sourceAddress" }
                    MapRow { label: "Excel: 报警规则"; value: "Huayan: alarmTemplate" }
                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 126; radius: 8; color: panelAlt; border.width: 1; border.color: border
                        Text { anchors.fill: parent; anchors.margins: 10; text: "导入结果报告\n✓ 可直接导入：124 条\n△ 需要确认：4 条\n✓ 创建设备实例：6 台\n✓ 创建趋势模板：8 条\n△ 报警阈值缺失：2 条"; color: muted; font.pixelSize: 12; font.family: bodyFont; wrapMode: Text.WordWrap }
                    }
                    Item { Layout.fillHeight: true }
                }
            }
        }
    }

    component ActionButton: Rectangle { property string text: ""; property color fill: panelSoft; property color textColor: ink; implicitWidth: 86; implicitHeight: 32; radius: 5; color: fill; border.width: 1; border.color: border; Text { anchors.centerIn: parent; text: parent.text; color: parent.textColor; font.pixelSize: 12; font.bold: true; font.family: bodyFont } }
    component StatCard: Rectangle { property string title; property string value; property string note; property bool warning: false; Layout.fillWidth: true; Layout.fillHeight: true; radius: 8; color: panel; border.width: 1; border.color: warning ? "#f2b84b" : border; Column { anchors.fill: parent; anchors.margins: 12; spacing: 5; Text { text: title; color: muted; font.pixelSize: 12; font.family: bodyFont } Text { text: value; color: warning ? "#f2b84b" : ink; font.pixelSize: 26; font.bold: true; font.family: monoFont } Text { text: note; color: highlight; font.pixelSize: 11; font.family: bodyFont } } }
    component RecognizeRow: Rectangle { property string label; property string value; property bool ok: true; Layout.fillWidth: true; implicitHeight: 30; radius: 5; color: panelAlt; border.width: 1; border.color: ok ? border : "#f2b84b"; Text { x: 10; anchors.verticalCenter: parent.verticalCenter; text: (ok ? "✓ " : "△ ") + label; color: ok ? ink : "#f2b84b"; font.pixelSize: 12; font.family: bodyFont } Text { anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter; text: value; color: muted; font.pixelSize: 12; font.family: monoFont } }
    component HeaderRow: Rectangle { Layout.fillWidth: true; implicitHeight: 30; color: "#0d1a25"; border.width: 1; border.color: border; Row { anchors.fill: parent; anchors.leftMargin: 8; HeaderCell { text: "设备编号"; w: 88 } HeaderCell { text: "点位名称"; w: 110 } HeaderCell { text: "描述"; w: 160 } HeaderCell { text: "类型"; w: 78 } HeaderCell { text: "协议"; w: 82 } HeaderCell { text: "地址/Topic"; w: 120 } HeaderCell { text: "单位"; w: 60 } HeaderCell { text: "读写"; w: 52 } HeaderCell { text: "报警"; w: 80 } } }
    component HeaderCell: Text { property int w: 80; width: w; text: ""; color: muted; font.pixelSize: 11; font.bold: true; font.family: bodyFont; verticalAlignment: Text.AlignVCenter }
    component PointRow: Rectangle { property string device; property string name; property string desc; property string type; property string proto; property string addr; property string unit; property string rw; property string alarm; property bool active: false; Layout.fillWidth: true; implicitHeight: 34; color: active ? "#153a54" : "#0f1b27"; border.width: 1; border.color: active ? highlight : "#1e3448"; Row { anchors.fill: parent; anchors.leftMargin: 8; Cell { text: device; w: 88 } Cell { text: name; w: 110; mono: true } Cell { text: desc; w: 160 } Cell { text: type; w: 78; mono: true } Cell { text: proto; w: 82 } Cell { text: addr; w: 120; mono: true } Cell { text: unit; w: 60 } Cell { text: rw; w: 52; mono: true } Cell { text: alarm; w: 80 } } }
    component Cell: Text { property int w: 80; property bool mono: false; width: w; text: ""; color: ink; font.pixelSize: 12; font.family: mono ? root.monoFont : root.bodyFont; verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight }
    component MapRow: Rectangle { property string label; property string value; Layout.fillWidth: true; implicitHeight: 34; radius: 5; color: panelAlt; border.width: 1; border.color: border; Column { anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter; Text { text: label; color: muted; font.pixelSize: 10; font.family: bodyFont } Text { text: value; color: ink; font.pixelSize: 12; font.bold: true; font.family: monoFont } } }
}
