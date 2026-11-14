pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0

// 运行态水泵（② 模型驱动看板；②-2 事件驱动绑定）。
// ②-2：用 tagManager.tagValueChanged 信号订阅替代 500ms 轮询；初始值由
// Component.onCompleted 拉取一次。
// bindingModels：sourceRef -> targetProperty。优先使用宿主透传的元数据绑定，
// 缺省回退到内嵌 demo 绑定（对接 MockTagService 的 pressure / flow_rate / motor_status）。
// 属性词汇必须与资产 bindableProperties 及运行时 HyPump.qml 完全一致
//（dischargePressure / flowRate / isRunning / hasAlarm），否则在 Runtime 静默丢弃。
// 颜色统一走已冻结的浅色 DesignSystem，避免出现「深色图元块 + 浅色工作台」割裂。
Item {
    id: root
    property string assetId: ""
    property string title: "水泵"
    // 规范词汇（与资产 bindableProperties / 运行时 HyPump.qml 一致）。
    property var dischargePressure: 0
    property var flowRate: 0
    property bool isRunning: false
    property bool hasAlarm: false
    // Retain the industrial pump's canonical 0/1/2/3 operational state when
    // Designer switches to live preview; never paint an offline asset green.
    property int currentState: 0
    readonly property bool running: isRunning === true || isRunning === "运行"
    readonly property bool fault: hasAlarm === true || hasAlarm === "故障" || currentState === 2
    readonly property bool offline: currentState === 1
    readonly property bool warning: currentState === 3
    // 内嵌 demo 回退绑定（原型期使用；宿主若透传 componentMetadata.bindingModels 则以其为准）。
    property var bindingModels: [
        { sourceRef: "pressure", targetProperty: "dischargePressure" },
        { sourceRef: "flow_rate", targetProperty: "flowRate" },
        { sourceRef: "motor_status", targetProperty: "isRunning" }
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
        color: HyTokens.surfacePanel
        border.width: 1
        border.color: root.fault ? HyTokens.stateCritical
                      : root.warning ? HyTokens.stateWarning : HyTokens.borderSubtle

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 4
            Text { text: root.title; color: HyTokens.textPrimary; font.pixelSize: 13; font.bold: true }
            Text {
                text: root.offline ? "离线" : root.running ? "运行中" : "停止"
                color: root.offline ? HyTokens.textDisabled
                       : root.running ? HyTokens.stateGood : HyTokens.textSecondary
                font.pixelSize: 12
            }
            Text { text: "压力 " + (root.dischargePressure !== undefined && root.dischargePressure !== null ? root.dischargePressure : "--") + " MPa"; color: HyTokens.brandPrimary; font.pixelSize: 13 }
            Text { text: "流量 " + (root.flowRate !== undefined && root.flowRate !== null ? root.flowRate : "--") + " m³/h"; color: HyTokens.brandPrimary; font.pixelSize: 13 }
            Text {
                text: root.fault ? "故障" : root.warning ? "预警"
                      : root.offline ? "离线" : "正常"
                color: root.fault ? HyTokens.stateCritical
                       : root.warning ? HyTokens.stateWarning
                       : root.offline ? HyTokens.textDisabled : HyTokens.stateGood
                font.pixelSize: 11
            }
        }
    }
}
