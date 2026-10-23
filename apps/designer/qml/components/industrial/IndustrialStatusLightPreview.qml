pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 设计时预览构件（② 模型驱动看板 / 资产构件）：渲染设计态状态指示灯。
// 实时值由运行态 IndustrialStatusLightRuntime.qml 经 tagManager 绑定，这里只展示设计态。
Item {
    id: root
    property string assetId: ""
    property string title: "状态灯"
    property string label: ""
    property bool on: true
    property string status: "normal"   // normal | warning | alarm

    readonly property color dotColor: !root.on ? "#5b6472"
        : (root.status === "alarm" ? "#e0533d"
           : (root.status === "warning" ? "#e0a93d" : "#5fd39b"))

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: "#161c26"
        border.width: 1
        border.color: root.on ? (root.status === "alarm" ? "#e0533d"
                                 : (root.status === "warning" ? "#e0a93d" : "#2c3a4f"))
                              : "#3a3f4a"

        RowLayout {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 8
            Rectangle {
                width: 14
                height: 14
                radius: 7
                color: root.dotColor
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1
                Text {
                    text: (root.label && root.label.length > 0) ? root.label : root.title
                    color: "#cdd6e4"
                    font.pixelSize: 12
                    font.bold: true
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
                Text {
                    text: !root.on ? "停止"
                         : (root.status === "alarm" ? "报警"
                            : (root.status === "warning" ? "预警" : "正常"))
                    color: root.dotColor
                    font.pixelSize: 11
                }
            }
        }
    }
}
