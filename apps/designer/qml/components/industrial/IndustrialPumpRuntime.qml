pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import "../../../common/qml/theme" as SharedTokens

// 运行态水泵（② 模型驱动看板；②-2 事件驱动绑定）。
// ②-2：用 tagManager.tagValueChanged 信号订阅替代 500ms 轮询；初始值由
// Component.onCompleted 拉取一次。
// bindingModels：sourceRef -> targetProperty。优先使用宿主透传的元数据绑定，
// 缺省回退到内嵌 demo 绑定（对接 MockTagService 的 pressure / flow_rate / motor_status）。
// 颜色全部走共享令牌宿主，不再写死散值（qml-style-scatter 门禁）。
Item {
    id: root
    property var tokens: SharedTokens.HySharedDesignTokens
    property string assetId: ""
    property string title: "水泵"
    property string motorStatus: "运行"
    readonly property bool running: motorStatus === "运行"
    readonly property bool fault: motorStatus === "故障"
    property var pressure: 0
    property var flow: 0
    // 内嵌 demo 回退绑定（原型期使用；宿主若透传 componentMetadata.bindingModels 则以其为准）。
    property var bindingModels: [
        { sourceRef: "pressure", targetProperty: "pressure" },
        { sourceRef: "flow_rate", targetProperty: "flow" },
        { sourceRef: "motor_status", targetProperty: "motorStatus" }
    ]

    function applyBinding(model) {
        if (!model)
            return
        var ref = model.sourceRef || model.tag || ""
        if (ref === "" || typeof tagManager === "undefined")
            return
        try {
            var v = tagManager.getTagValue(ref)
            if (v !== undefined && v !== null)
                root[model.targetProperty] = v
        } catch (e) {
        }
    }

    function applyTagUpdate(name, newValue) {
        if (name === undefined || name === null)
            return
        for (var i = 0; i < root.bindingModels.length; ++i) {
            var m = root.bindingModels[i]
            var ref = m ? (m.sourceRef || m.tag || "") : ""
            if (ref === name) {
                try { root[m.targetProperty] = newValue } catch (e) {}
            }
        }
    }

    Component.onCompleted: {
        for (var i = 0; i < root.bindingModels.length; ++i)
            root.applyBinding(root.bindingModels[i])
    }

    Connections {
        target: (typeof tagManager !== "undefined") ? tagManager : null
        function onTagValueChanged(name, newValue) {
            root.applyTagUpdate(name, newValue)
        }
    }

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
