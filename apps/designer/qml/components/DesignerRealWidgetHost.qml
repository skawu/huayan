pragma ComponentBehavior: Bound
import QtQuick

// T6-1 提取：真实控件渲染宿主（原 HyDesignerWindow.qml 的 realWidgetComponent）
import "../../../common/qml/theme" as SharedTokens
Item {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: widgetHost
    required property string nodeId
    required property string nodeLabel
    required property string nodeKind
    required property var nodeData
    required property var componentMetadata
    required property var componentProperties
    required property int nodeZIndex
    required property bool nodeLocked
    required property bool nodeVisible
    property color nodeFill: tokens.colorAccent

    width: 140; height: 92
    z: nodeZIndex
    visible: nodeVisible

    DesignerComponentHost {
        anchors.fill: parent
        componentMetadata: widgetHost.componentMetadata
        componentProperties: widgetHost.componentProperties
        componentKind: widgetHost.nodeKind
        fallbackFill: widgetHost.nodeFill
        selected: widgetHost.selected
    }

    // 选中高亮
    Rectangle {
        anchors.fill: parent
        anchors.margins: -2
        visible: widgetHost.selected
        color: "transparent"
        border.width: 2
        border.color: tokens.pageAccentPrimary
        radius: 4
    }

    // 锁定遮罩
    Rectangle {
        anchors.fill: parent
        visible: widgetHost.nodeLocked
        color: "#000000"
        opacity: 0.15
        radius: 4
    }
}
