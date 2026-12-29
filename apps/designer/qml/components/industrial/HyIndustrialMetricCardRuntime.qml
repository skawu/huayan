pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0

// 运行态指标卡（② 模型驱动看板；②-2 事件驱动绑定）。
// ②-2：用 tagManager.tagValueChanged 信号订阅替代 500ms 轮询；初始值由
// Component.onCompleted 拉取一次，保证首屏即有数据。
// bindingModels：sourceRef -> targetProperty。优先使用宿主透传的元数据绑定，
// 缺省回退到内嵌 demo 绑定（对接 MockTagService 的 pressure / motor_status）。
// 颜色统一走已冻结的浅色 DesignSystem，避免出现「深色图元块 + 浅色工作台」割裂。
Item {
    id: root
    property string assetId: ""
    property string title: "指标卡"
    property string unit: ""
    property var value: 0
    property string motorStatus: "运行"
    readonly property string status: motorStatus === "故障" ? "alarm"
                                      : (motorStatus === "停止" ? "warning" : "normal")
    // 内嵌 demo 回退绑定（原型期使用；宿主若透传 componentMetadata.bindingModels 则以其为准）。
    property var bindingModels: [
        { sourceRef: "pressure", targetProperty: "value" },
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

    // 信号驱动：仅更新与变更标签匹配的绑定（②-2 核心，替代轮询）。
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
        color: HyTokens.authoredColor("surfacePanel")
        border.width: 1
        border.color: root.status === "alarm" ? HyTokens.authoredColor("stateCritical")
                     : (root.status === "warning" ? HyTokens.authoredColor("stateWarning") : HyTokens.authoredColor("borderSubtle"))

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 6
            Text {
                text: root.title
                color: HyTokens.authoredColor("textPrimary")
                font.pixelSize: 13
                font.bold: true
            }
            Text {
                text: (root.value !== undefined && root.value !== null ? root.value : "--")
                      + (root.unit ? " " + root.unit : "")
                color: HyTokens.authoredColor("brandPrimary")
                font.pixelSize: 26
                font.bold: true
            }
            Text {
                text: root.status === "alarm" ? "告警"
                     : (root.status === "warning" ? "预警" : "正常")
                color: root.status === "alarm" ? HyTokens.authoredColor("stateCritical")
                     : (root.status === "warning" ? HyTokens.authoredColor("stateWarning") : HyTokens.authoredColor("stateGood"))
                font.pixelSize: 11
            }
        }
    }
}
