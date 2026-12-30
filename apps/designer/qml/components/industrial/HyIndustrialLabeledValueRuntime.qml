pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

// 运行态标签数值构件（② 模型驱动看板 / 资产构件）。与 HyIndustrialLabeledValuePreview 同视觉，
// 但经 tagManager 绑定实时标签值驱动 value/label/unit/status，并在「真实接入」(REAL) 模式下
// 由 HyComponentHost 加载。
// bindingModels：sourceRef -> targetProperty（value/label/unit/status/emphasis）。
// 优先使用宿主透传的元数据绑定；若宿主未透传（资产默认 bindingModels 为空），
// 回退到内嵌 demo 绑定（对接 MockTagService 的 pressure）。
Item {
    id: root
    property string assetId: ""
    property string title: "标签数值"
    property string label: ""
    property var value: "--"
    property string unit: ""
    property string status: "normal"   // normal | warning | alarm
    property bool emphasis: false

    // 内嵌 demo 回退绑定（原型期使用；宿主若透传 componentMetadata.bindingModels 则以其为准）。
    readonly property var _defaultBindingModels: [
        { sourceRef: "pressure", targetProperty: "value" }
    ]
    property var bindingModels: _defaultBindingModels

    readonly property color dotColor: root.status === "alarm" ? HyTokens.authoredColor("stateCritical")
        : (root.status === "warning" ? HyTokens.authoredColor("stateWarning") : HyTokens.authoredColor("stateGood"))

    // 通用绑定消费：把 tag 值写入目标运行态属性（value/label/unit/status/emphasis）。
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

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: root.emphasis ? HyTokens.authoredColor("brandSoft") : HyTokens.authoredColor("surfacePanel")
        border.width: 1
        border.color: root.status === "alarm" ? HyTokens.authoredColor("stateCritical")
                     : (root.status === "warning" ? HyTokens.authoredColor("stateWarning") : HyTokens.authoredColor("borderSubtle"))

        RowLayout {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 8
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1
                Text {
                    text: (root.label && root.label.length > 0) ? root.label : root.title
                    color: HyTokens.authoredColor("textSecondary")
                    font.pixelSize: 11
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
                RowLayout {
                    spacing: 4
                    Text {
                        text: (root.value !== undefined && root.value !== null) ? String(root.value) : "--"
                        color: HyTokens.authoredColor("brandPrimary")
                        font.pixelSize: 18
                        font.bold: true
                    }
                    Text {
                        text: root.unit ? root.unit : ""
                        color: HyTokens.authoredColor("textSecondary")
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
