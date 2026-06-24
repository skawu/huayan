pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    color: "#07111b"
    property color panel: "#101a26"
    property color panelAlt: "#162332"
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
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 64
            color: "#0b1219"
            border.width: 1
            border.color: border
            RowLayout { anchors.fill: parent; anchors.leftMargin: 16; anchors.rightMargin: 16; spacing: 16
                Label { text: "Huayan Runtime"; color: ink; font.pixelSize: 22; font.bold: true; font.family: headingFont }
                Label { text: "煤矿皮带运输系统"; color: highlight; font.pixelSize: 16; font.family: headingFont }
                Item { Layout.fillWidth: true }
                StatusPill { text: "通信正常"; colorValue: "#24d18b" }
                StatusPill { text: "报警 5"; colorValue: "#ff9f43" }
                Label { text: "engineer"; color: muted; font.pixelSize: 13; font.family: bodyFont }
                Label { text: "2026/06/24 10:24:36"; color: ink; font.pixelSize: 14; font.family: monoFont }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            Rectangle {
                Layout.preferredWidth: 210
                Layout.fillHeight: true
                color: "#0d1722"
                border.width: 1
                border.color: border
                ColumnLayout { anchors.fill: parent; anchors.margins: 10; spacing: 8
                    NavItem { text: "总览监控"; active: true }
                    NavItem { text: "区域监控" }
                    NavItem { text: "设备列表" }
                    NavItem { text: "报警中心" }
                    NavItem { text: "趋势中心" }
                    NavItem { text: "视频联动" }
                    Item { Layout.fillHeight: true }
                    Rectangle { Layout.fillWidth: true; implicitHeight: 92; radius: 8; color: panelAlt; border.width: 1; border.color: border
                        Text { anchors.fill: parent; anchors.margins: 10; text: "运行摘要\n设备在线：36/38\n通信链路：4\n当前班次：早班"; color: muted; font.pixelSize: 12; font.family: bodyFont; wrapMode: Text.WordWrap }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: "#08131f"
                border.width: 1
                border.color: "#17334b"
                Item {
                    anchors.fill: parent
                    anchors.margins: 16
                    Text { x: 20; y: 10; text: "运输系统实时总览"; color: ink; font.pixelSize: 24; font.bold: true; font.family: headingFont }
                    Text { x: 20; y: 44; text: "皮带 / 转载点 / 水泵房 / 煤仓 / 视频联动"; color: muted; font.pixelSize: 13; font.family: bodyFont }
                    RuntimeMetric { x: 20; y: 86; title: "瞬时流量"; value: "1250.6 t/h" }
                    RuntimeMetric { x: 220; y: 86; title: "累计产量"; value: "12580.3 t" }
                    RuntimeMetric { x: 420; y: 86; title: "平均带速"; value: "2.35 m/s" }
                    RuntimeMetric { x: 620; y: 86; title: "在线设备"; value: "36/38" }
                    RuntimeConveyor { x: 120; y: 230; width: 520; title: "1#皮带机"; status: "运行"; statusColor: "#24d18b"; speed: "2.35 m/s"; current: "56.3 A" }
                    RuntimeConveyor { x: 260; y: 410; width: 560; title: "2#皮带机"; status: "运行"; statusColor: "#24d18b"; speed: "2.30 m/s"; current: "54.1 A" }
                    RuntimeConveyor { x: 130; y: 610; width: 550; title: "3#皮带机"; status: "停止"; statusColor: "#ef5350"; speed: "0.00 m/s"; current: "0.0 A" }
                    RuntimeTransfer { x: 720; y: 220; title: "转载点1"; status: "运行"; fill: "#24d18b" }
                    RuntimeTransfer { x: 900; y: 395; title: "转载点2"; status: "故障"; fill: "#ff9f43" }
                    RuntimeTransfer { x: 735; y: 600; title: "转载点3"; status: "运行"; fill: "#24d18b" }
                    RuntimeSilo { x: 1010; y: 545 }
                    RuntimePump { x: 70; y: 780 }
                    ControlStrip { x: 570; y: 810 }
                }
            }

            Rectangle {
                Layout.preferredWidth: 340
                Layout.fillHeight: true
                color: "#0d1722"
                border.width: 1
                border.color: border
                ColumnLayout { anchors.fill: parent; anchors.margins: 10; spacing: 8
                    InfoPanel { title: "设备详情"; body: "当前设备：1#皮带机\n状态：运行\n带速：2.35 m/s\n电流：56.3 A\n控制权限：允许"; h: 150 }
                    TrendPanel { }
                    InfoPanel { title: "当前报警"; body: "△ 2#转载点堵塞预警\n✕ 3#皮带停机\n△ 水泵压力低限\n△ 摄像头2离线\n△ 煤仓料位高限"; h: 150 }
                    VideoPanel { }
                    Item { Layout.fillHeight: true }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 92
            color: "#0b1219"
            border.width: 1
            border.color: border
            TextArea { anchors.fill: parent; anchors.margins: 8; readOnly: true; background: null; color: "#c4d2df"; font.pixelSize: 12; font.family: monoFont; text: "10:24:01 操作 engineer 启动 1#皮带机 成功\n10:24:05 报警 2#转载点 堵塞预警\n10:24:08 联动 Camera102 已打开\n10:24:12 趋势 1#皮带机带速刷新 2.35 m/s" }
        }
    }

    component StatusPill: Rectangle { property string text: ""; property color colorValue: "#24d18b"; implicitWidth: Math.max(78, label.implicitWidth + 24); implicitHeight: 26; radius: 13; color: "#10283c"; border.width: 1; border.color: colorValue; Text { id: label; anchors.centerIn: parent; text: parent.text; color: parent.colorValue; font.pixelSize: 12; font.bold: true; font.family: bodyFont } }
    component NavItem: Rectangle { property string text: ""; property bool active: false; Layout.fillWidth: true; implicitHeight: 42; radius: 6; color: active ? "#153a54" : "transparent"; border.width: active ? 1 : 0; border.color: highlight; Text { anchors.verticalCenter: parent.verticalCenter; x: 16; text: parent.text; color: active ? ink : muted; font.pixelSize: 14; font.bold: active; font.family: bodyFont } }
    component RuntimeMetric: Rectangle { property string title: ""; property string value: ""; width: 178; height: 86; radius: 8; color: panel; border.width: 1; border.color: border; Column { anchors.fill: parent; anchors.margins: 10; spacing: 5; Text { text: title; color: muted; font.pixelSize: 12; font.family: bodyFont } Text { text: value; color: highlight; font.pixelSize: 20; font.bold: true; font.family: monoFont } } }
    component RuntimeConveyor: Item { id: conv; property string title; property string status; property color statusColor; property string speed; property string current; height: 100; Rectangle { x: 0; y: 40; width: parent.width; height: 26; radius: 13; color: "#26394a"; border.width: 2; border.color: "#6d8497" } Repeater { model: 8; Rectangle { required property int index; x: 42 + index * ((conv.width - 84) / 7); y: 31; width: 14; height: 44; radius: 7; color: "#52697d"; border.width: 1; border.color: "#8da5bf" } } Text { x: 8; y: 4; text: title; color: ink; font.pixelSize: 15; font.bold: true } Rectangle { x: 126; y: 0; width: 66; height: 24; radius: 12; color: statusColor; Text { anchors.centerIn: parent; text: status; color: "#061018"; font.pixelSize: 12; font.bold: true } } Text { x: 210; y: 4; text: speed + "  " + current; color: "#9fd3ff"; font.pixelSize: 13; font.family: monoFont } }
    component RuntimeTransfer: Rectangle { property string title; property string status; property color fill; width: 142; height: 100; radius: 10; color: panel; border.width: 1; border.color: border; Text { anchors.horizontalCenter: parent.horizontalCenter; y: 12; text: title; color: ink; font.pixelSize: 14; font.bold: true } Rectangle { anchors.horizontalCenter: parent.horizontalCenter; y: 58; width: 70; height: 24; radius: 12; color: fill; Text { anchors.centerIn: parent; text: status; color: "#061018"; font.pixelSize: 12; font.bold: true } } }
    component RuntimeSilo: Rectangle { width: 210; height: 180; radius: 10; color: panel; border.width: 1; border.color: border; Text { x: 14; y: 12; text: "煤仓料位"; color: ink; font.pixelSize: 15; font.bold: true } Rectangle { x: 72; y: 48; width: 72; height: 92; radius: 8; color: "#233949"; border.width: 2; border.color: "#6aa5c8" } Rectangle { x: 77; y: 96; width: 62; height: 38; color: "#3f4850" } Text { x: 50; y: 148; text: "3.25 m / 高限"; color: "#ffcf6b"; font.pixelSize: 14; font.bold: true; font.family: monoFont } }
    component RuntimePump: Rectangle { width: 390; height: 126; radius: 10; color: panel; border.width: 1; border.color: border; Text { x: 16; y: 12; text: "水泵房"; color: ink; font.pixelSize: 15; font.bold: true } Text { x: 16; y: 48; text: "水泵1 运行  压力 0.42 MPa  电流 12.4 A"; color: "#9fd3ff"; font.pixelSize: 13; font.family: monoFont } Text { x: 16; y: 78; text: "水泵2 停止  压力 0.00 MPa  电流 0.0 A"; color: muted; font.pixelSize: 13; font.family: monoFont } }
    component ControlStrip: Rectangle { width: 460; height: 86; radius: 10; color: panel; border.width: 1; border.color: border; ControlButton { x: 18; y: 26; label: "启动"; fill: "#24d18b" } ControlButton { x: 126; y: 26; label: "停止"; fill: "#ef5350" } ControlButton { x: 234; y: 26; label: "复位"; fill: "#4eb2ff" } ControlButton { x: 342; y: 26; label: "静音"; fill: "#6b7886" } }
    component ControlButton: Rectangle { property string label; property color fill; width: 88; height: 34; radius: 6; color: fill; Text { anchors.centerIn: parent; text: label; color: "#061018"; font.pixelSize: 13; font.bold: true; font.family: bodyFont } }
    component InfoPanel: Rectangle { property string title; property string body; property int h: 120; Layout.fillWidth: true; Layout.preferredHeight: h; radius: 8; color: panel; border.width: 1; border.color: border; Text { x: 12; y: 10; text: title; color: ink; font.pixelSize: 15; font.bold: true; font.family: headingFont } Text { x: 12; y: 38; width: parent.width - 24; text: body; color: muted; font.pixelSize: 12; font.family: bodyFont; wrapMode: Text.WordWrap; lineHeight: 1.15 } }
    component TrendPanel: Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 170; radius: 8; color: panel; border.width: 1; border.color: border; Text { x: 12; y: 10; text: "实时趋势"; color: ink; font.pixelSize: 15; font.bold: true; font.family: headingFont } Canvas { x: 18; y: 50; width: parent.width - 36; height: 90; onPaint: { var ctx = getContext("2d"); ctx.clearRect(0,0,width,height); ctx.strokeStyle = "#23425f"; for (var i=0;i<5;i++){ctx.beginPath();ctx.moveTo(0,i*20);ctx.lineTo(width,i*20);ctx.stroke()} ctx.strokeStyle = "#4eb2ff"; ctx.lineWidth = 2; ctx.beginPath(); ctx.moveTo(0,70); ctx.lineTo(50,54); ctx.lineTo(100,60); ctx.lineTo(150,38); ctx.lineTo(210,44); ctx.lineTo(width,28); ctx.stroke(); } } }
    component VideoPanel: Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 160; radius: 8; color: panel; border.width: 1; border.color: border; Text { x: 12; y: 10; text: "联动视频"; color: ink; font.pixelSize: 15; font.bold: true; font.family: headingFont } Rectangle { x: 16; y: 42; width: parent.width - 32; height: 94; radius: 6; color: "#08131f"; border.width: 1; border.color: "#345f80"; Text { anchors.centerIn: parent; text: "Camera101  1#皮带机头"; color: highlight; font.pixelSize: 13; font.family: monoFont } } }
}
