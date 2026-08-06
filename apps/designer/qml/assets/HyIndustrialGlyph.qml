// HyIndustrialGlyph — 工业设备主体：透明背景、默认尺寸、真实锚点与状态叠加。
// 消费 HyAssetLoader 已验证 loaded item 的真实锚点，不做伪锚点。
// 边界：只承载几何与状态叠加；业务控制逻辑、模型语义不在此处。
import QtQuick

Item {
    id: root
    implicitWidth: 160
    implicitHeight: 100

    property string assetId: ""
    property string assetVersion: ""
    property var semanticStateArgs: ({ quality: "good", severity: "none",
                                      freshness: "live", simulation: "real", online: "online" })
    property bool showState: true

    // 只读资产加载器
    readonly property var loader: assetLoader

    // 真实锚点（来自 loaded item，非均匀伪摆）
    readonly property var assetAnchors: assetLoader.assetAnchors

    // 换算后的锚点世界坐标（相对 root 左上角）
    // 位置 = item.x + normalizedAnchor.x * item.width
    function anchorPoint(anchorName) {
        var a = null
        var arr = root.assetAnchors
        for (var i = 0; i < arr.length; ++i) {
            if (arr[i].name === anchorName) { a = arr[i]; break }
        }
        if (a === null) return Qt.point(assetLoader.width / 2, assetLoader.height / 2)
        return Qt.point(a.x * assetLoader.width, a.y * assetLoader.height)
    }

    // 资产主体（HyAssetLoader 加载登记 QML 组件）
    HyAssetLoader {
        id: assetLoader
        anchors.fill: parent
        assetId: root.assetId
        assetVersion: root.assetVersion
    }

    // 状态叠加（只消费 DesignerAssets.composeState 投影）
    HySemanticState {
        id: stateOverlay
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 4
        quality: root.semanticStateArgs.quality
        severity: root.semanticStateArgs.severity
        freshness: root.semanticStateArgs.freshness
        simulation: root.semanticStateArgs.simulation
        online: root.semanticStateArgs.online
        visible: root.showState
        scale: parent.width < 120 ? 75 : 100
    }

    // 调试/编辑用锚点标记（来自真实锚点位置）
    Repeater {
        model: root.assetAnchors
        delegate: Rectangle {
            width: 6; height: 6
            radius: 3
            color: "#4dd0e1"
            x: modelData.x !== undefined ? modelData.x * assetLoader.width - width / 2 : 0
            y: modelData.y !== undefined ? modelData.y * assetLoader.height - height / 2 : 0
            visible: false   // 默认隐藏，仅调试时开启
        }
    }
}
