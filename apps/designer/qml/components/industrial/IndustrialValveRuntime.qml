pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0

// 运行态阀门（② 模型驱动看板；②-2 事件驱动绑定）。
// 属性词汇必须与资产 bindableProperties 完全一致，否则在 Runtime 静默丢弃。
Item {
    id: root
    property string title: "阀门"
    property bool hasAlarm: false
    property var openPercent: 0
    property var medium: ""
    readonly property bool alarm: hasAlarm === true || hasAlarm === "故障"
    readonly property real openPct: (openPercent !== undefined && openPercent !== null) ? Math.max(0, Math.min(100, parseFloat(openPercent))) : 0
    property var bindingModels: [
        { sourceRef: "opening", targetProperty: "openPercent" },
        { sourceRef: "alarm", targetProperty: "hasAlarm" }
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
        } catch (e) { }
    }

    function applyTagUpdate(name, newValue) {
        if (name === undefined || name === null)
            return
        for (var i = 0; i < root.bindingModels.length; ++i) {
            var m = root.bindingModels[i]
            var ref = m ? (m.sourceRef || m.tag || "") : ""
            if (ref === name) {
                try { root[m.targetProperty] = newValue } catch (e) { }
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
        border.color: root.alarm ? HyTokens.stateCritical : HyTokens.borderSubtle

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 6
            Text { text: root.title; color: HyTokens.textPrimary; font.pixelSize: 13; font.bold: true }
            Item {
                width: parent.width
                height: Math.max(48, parent.height - 64)
                Rectangle {
                    anchors.centerIn: parent
                    width: Math.min(parent.width, parent.height) * 0.7
                    height: width
                    rotation: 45
                    radius: 6
                    color: "transparent"
                    border.width: 2
                    border.color: root.alarm ? HyTokens.stateCritical : (root.openPct > 0 ? HyTokens.brandPrimary : HyTokens.borderSubtle)
                }
                Text {
                    anchors.centerIn: parent
                    text: (root.openPercent !== undefined && root.openPercent !== null ? root.openPercent : "--") + "%"
                    color: HyTokens.textPrimary
                    font.pixelSize: 13
                    font.bold: true
                }
            }
            Text {
                text: (root.openPct > 0 ? "开启" : "关闭") + (root.alarm ? " · 故障" : "")
                color: root.alarm ? HyTokens.stateCritical : HyTokens.stateGood
                font.pixelSize: 11
            }
        }
    }
}
