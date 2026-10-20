pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls

// 设计时预览构件（② 模型驱动看板 / 资产构件）：渲染设计态标题 / 数值 / 单位 / 状态。
// 实时值由运行态 IndustrialMetricCardRuntime.qml 经 tagManager 绑定，这里只展示设计态。
Item {
    id: root
    property string assetId: ""
    property string title: "指标卡"
    property string unit: ""
    property var value: 0
    property string status: "normal"

    Rectangle {
        anchors.fill: parent
        radius: 12
        color: "#161c26"
        border.width: 1
        border.color: root.status === "alarm" ? "#e0533d"
                     : (root.status === "warning" ? "#e0a93d" : "#2c3a4f")

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 6
            Text {
                text: root.title
                color: "#cdd6e4"
                font.pixelSize: 13
                font.bold: true
                width: parent.width
                elide: Text.ElideRight
            }
            Text {
                text: (root.value !== undefined && root.value !== null ? root.value : "--")
                      + (root.unit ? " " + root.unit : "")
                color: "#ffffff"
                font.pixelSize: 26
                font.bold: true
            }
            Text {
                text: root.status === "alarm" ? "告警"
                     : (root.status === "warning" ? "预警" : "正常")
                color: root.status === "alarm" ? "#e0533d"
                     : (root.status === "warning" ? "#e0a93d" : "#5fd39b")
                font.pixelSize: 11
            }
        }
    }
}
