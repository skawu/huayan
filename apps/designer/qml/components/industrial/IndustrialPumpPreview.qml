pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls

// 设计时预览构件（② 模型驱动看板 / 资产构件）：渲染设计态水泵状态。
Item {
    id: root
    property string assetId: ""
    property string title: "水泵"
    property bool running: true
    property bool fault: false
    property var pressure: 0
    property var flow: 0

    Rectangle {
        anchors.fill: parent
        radius: 12
        color: "#161c26"
        border.width: 1
        border.color: root.fault ? "#e0533d" : (root.running ? "#2c3a4f" : "#3a3f4a")

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 4
            Text { text: root.title; color: "#cdd6e4"; font.pixelSize: 13; font.bold: true }
            Text { text: root.running ? "运行中" : "停止"; color: root.running ? "#5fd39b" : "#9aa3b2"; font.pixelSize: 12 }
            Text { text: "压力 " + (root.pressure !== undefined && root.pressure !== null ? root.pressure : "--") + " MPa"; color: "#ffffff"; font.pixelSize: 13 }
            Text { text: "流量 " + (root.flow !== undefined && root.flow !== null ? root.flow : "--") + " m³/h"; color: "#ffffff"; font.pixelSize: 13 }
            Text { text: root.fault ? "故障" : "正常"; color: root.fault ? "#e0533d" : "#5fd39b"; font.pixelSize: 11 }
        }
    }
}
