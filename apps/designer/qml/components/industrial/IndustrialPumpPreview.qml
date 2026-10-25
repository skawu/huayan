pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import "../../../common/qml/theme" as SharedTokens

// 设计时预览构件（② 模型驱动看板 / 资产构件）：渲染设计态水泵状态。
// 颜色全部走共享令牌宿主，不再写死散值（qml-style-scatter 门禁）。
Item {
    id: root
    property var tokens: SharedTokens.HySharedDesignTokens
    property string assetId: ""
    property string title: "水泵"
    property bool running: true
    property bool fault: false
    property var pressure: 0
    property var flow: 0

    Rectangle {
        anchors.fill: parent
        radius: 12
        color: tokens.colorBgBase
        border.width: 1
        border.color: root.fault ? tokens.stateDanger
                     : (root.running ? tokens.colorBorder : tokens.colorBorder)

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 4
            Text { text: root.title; color: tokens.pageTextPrimary; font.pixelSize: 13; font.bold: true }
            Text { text: root.running ? "运行中" : "停止"; color: root.running ? tokens.stateSuccess : tokens.pageTextSecondary; font.pixelSize: 12 }
            Text { text: "压力 " + (root.pressure !== undefined && root.pressure !== null ? root.pressure : "--") + " MPa"; color: tokens.onAccentText; font.pixelSize: 13 }
            Text { text: "流量 " + (root.flow !== undefined && root.flow !== null ? root.flow : "--") + " m³/h"; color: tokens.onAccentText; font.pixelSize: 13 }
            Text { text: root.fault ? "故障" : "正常"; color: root.fault ? tokens.stateDanger : tokens.stateSuccess; font.pixelSize: 11 }
        }
    }
}
