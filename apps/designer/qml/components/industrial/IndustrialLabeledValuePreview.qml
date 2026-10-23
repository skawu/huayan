pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// 设计时预览构件（② 模型驱动看板 / 资产构件）：渲染设计态「标签 + 数值 + 状态点」。
// 实时值由运行态 IndustrialLabeledValueRuntime.qml 经 tagManager 绑定，这里只展示设计态。
Item {
    id: root
    property string assetId: ""
    property string title: "标签数值"
    property string label: ""
    property var value: "--"
    property string unit: ""
    property string status: "normal"   // normal | warning | alarm
    property bool emphasis: false

    readonly property color dotColor: root.status === "alarm" ? "#e0533d"
        : (root.status === "warning" ? "#e0a93d" : "#5fd39b")

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: root.emphasis ? "#1b2738" : "#161c26"
        border.width: 1
        border.color: "#2c3a4f"

        RowLayout {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 8
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1
                Text {
                    text: (root.label && root.label.length > 0) ? root.label : root.title
                    color: "#9aa3b2"
                    font.pixelSize: 11
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
                RowLayout {
                    spacing: 4
                    Text {
                        text: (root.value !== undefined && root.value !== null) ? String(root.value) : "--"
                        color: "#ffffff"
                        font.pixelSize: 18
                        font.bold: true
                    }
                    Text {
                        text: root.unit ? root.unit : ""
                        color: "#9aa3b2"
                        font.pixelSize: 12
                    }
                }
            }
            Rectangle {
                width: 10
                height: 10
                radius: 5
                color: root.dotColor
            }
        }
    }
}
