// HyIndustrialGlyph — 工业设备主体，透明背景、默认尺寸、锚点和设备视觉状态。
// 设计边界：只承载几何与状态叠加；业务控制逻辑、模型语义不在此处。
import QtQuick

Item {
    id: root
    implicitWidth: 160
    implicitHeight: 100

    // 由只读资产投影驱动（不持有可写仓库对象）
    property string glyphSource: ""        // 指向具体设备 SVG/QML
    property var anchorIds: []             // 可机器枚举的连接锚点 id
    property string semanticState: "good"  // 透传给 HySemanticState 的语义状态
    property bool showState: true

    // 设备主体（透明背景）
    Item {
        id: body
        anchors.fill: parent
        Image {
            id: glyphImage
            anchors.fill: parent
            source: root.glyphSource !== "" ? root.glyphSource : ""
            fillMode: Image.PreserveAspectFit
            visible: root.glyphSource !== ""
            smooth: true
        }
        // 无源时给出占位轮廓
        Rectangle {
            anchors.fill: parent
            color: "transparent"
            border.color: "#3a4a5a"
            border.width: 1
            radius: 4
            visible: root.glyphSource === ""
        }
    }

    // 状态叠加（不拥有业务控制逻辑）
    HySemanticState {
        id: stateOverlay
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 4
        quality: root.semanticState
        visible: root.showState
        scale: parent.width < 120 ? 75 : 100
    }

    // 锚点可视化（调试/编辑器用，可机器枚举）
    Repeater {
        model: root.anchorIds
        delegate: Rectangle {
            width: 6; height: 6
            radius: 3
            color: "#4dd0e1"
            x: (index % 4) * (parent.width / 4) + 4
            y: parent.height - 10
        }
    }
}
