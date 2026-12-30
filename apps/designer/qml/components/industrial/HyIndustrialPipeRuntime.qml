pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0

// 运行态管道（② 模型驱动看板；②-2 事件驱动绑定）。
// 属性词汇必须与资产 bindableProperties 完全一致，否则在 Runtime 静默丢弃。
Item {
    id: root
    property string title: "管道"
    property bool hasAlarm: false
    property var flowRate: 0
    property var pressure: 0
    property var medium: ""
    readonly property bool alarm: hasAlarm === true || hasAlarm === "报警"
    readonly property bool flowing: (flowRate !== undefined && flowRate !== null) ? parseFloat(flowRate) > 0 : false
    property var bindingModels: []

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
        color: HyTokens.authoredColor("surfacePanel")
        border.width: 1
        border.color: root.alarm ? HyTokens.authoredColor("stateCritical") : HyTokens.authoredColor("borderSubtle")

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 6
            Text { text: root.title; color: HyTokens.authoredColor("textPrimary"); font.pixelSize: 13; font.bold: true }
            Item {
                width: parent.width
                height: Math.max(40, parent.height - 64)
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    x: 4
                    width: parent.width - 8
                    height: 14
                    radius: 7
                    color: root.alarm ? HyTokens.authoredColor("stateCritical") : (root.flowing ? HyTokens.authoredColor("brandPrimary") : HyTokens.authoredColor("borderSubtle"))
                    opacity: 0.4
                }
                Text {
                    anchors.centerIn: parent
                    text: root.flowing ? "▶ 流动" : "■ 静止"
                    color: HyTokens.authoredColor("textPrimary")
                    font.pixelSize: 13
                    font.bold: true
                }
            }
            Text {
                text: "流量 " + (root.flowRate !== undefined && root.flowRate !== null ? root.flowRate : "--") + " m³/h"
                color: HyTokens.authoredColor("textPrimary")
                font.pixelSize: 12
            }
            Text {
                text: (root.pressure !== undefined && root.pressure !== null ? root.pressure : "--") + " MPa · " + (root.alarm ? "报警" : "正常")
                color: root.alarm ? HyTokens.authoredColor("stateCritical") : HyTokens.authoredColor("stateGood")
                font.pixelSize: 11
            }
        }
    }
}
