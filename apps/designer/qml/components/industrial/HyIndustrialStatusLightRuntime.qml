pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

// 运行态状态指示灯（② 模型驱动看板 / 资产构件）。
// 与 HyIndustrialStatusLightPreview 同视觉，但经 tagManager 绑定实时标签值驱动 on/status，
// 并在「真实接入」(REAL) 模式下由 HyComponentHost 加载。
// bindingModels：sourceRef -> targetProperty（targetProperty 须为 "state"，由 updateFromState 推导 on/status）。
// 优先使用宿主透传的元数据绑定；若宿主未透传（资产默认 bindingModels 为空），
// 回退到内嵌 demo 绑定（对接 MockTagService 的 motor_status）。
Item {
    id: root
    property string assetId: ""
    property string title: "状态灯"
    property string label: ""
    // Align live-preview API with HyStatusLight and the Designer preview:
    // this controls the descriptive label, not the operational status line.
    property bool showLabel: true
    property bool on: true
    property string status: "normal"   // normal | warning | alarm
    // 绑定目标属性：tag 值写入 state，再由 updateFromState 推导 on/status。
    property var state: ""

    // 内嵌 demo 回退绑定（原型期使用；宿主若透传 componentMetadata.bindingModels 则以其为准）。
    readonly property var _defaultBindingModels: [
        { sourceRef: "motor_status", targetProperty: "state" }
    ]
    property var bindingModels: _defaultBindingModels

    // tag 原始值 -> on/status。兼容字符串（运行/停止/故障 + RUN/STOP/FAULT/ALARM）与布尔/数字。
    function updateFromState(s) {
        var str = (s === undefined || s === null) ? "" : String(s)
        str = str.trim()
        if (str === "") { root.on = false; root.status = "normal"; return }
        var lower = str.toLowerCase()
        if (lower === "false" || lower === "0" || str === "停止" || str === "停") {
            root.on = false
            root.status = "normal"
        } else if (str === "故障" || lower === "fault" || lower === "alarm" || str === "报警") {
            root.on = true
            root.status = "alarm"
        } else if (str === "预警" || lower === "warn" || lower === "warning") {
            root.on = true
            root.status = "warning"
        } else {
            // 运行 / true / 1 / RUN / 其它 -> 运行正常
            root.on = true
            root.status = "normal"
        }
    }

    onStateChanged: root.updateFromState(root.state)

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
        // 宿主可能透传空 bindingModels（资产默认绑定为空），此时回退到内嵌 demo 绑定。
        if (!root.bindingModels || root.bindingModels.length === 0)
            root.bindingModels = root._defaultBindingModels
        for (var i = 0; i < root.bindingModels.length; ++i)
            root.applyBinding(root.bindingModels[i])
    }

    Connections {
        target: (typeof tagManager !== "undefined") ? tagManager : null
        function onTagValueChanged(name, newValue) {
            root.applyTagUpdate(name, newValue)
        }
    }

    readonly property color dotColor: !root.on ? HyTokens.textDisabled
        : (root.status === "alarm" ? HyTokens.stateCritical
           : (root.status === "warning" ? HyTokens.stateWarning : HyTokens.stateGood))

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: HyTokens.surfacePanel
        border.width: 1
        border.color: root.on ? (root.status === "alarm" ? HyTokens.stateCritical
                                 : (root.status === "warning" ? HyTokens.stateWarning
                                    : HyTokens.borderSubtle))
                              : HyTokens.borderStrong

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
                    visible: root.showLabel
                    text: (root.label && root.label.length > 0) ? root.label : root.title
                    color: HyTokens.textPrimary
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
