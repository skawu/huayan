pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0

// 运行态储罐（② 模型驱动看板；②-2 事件驱动绑定）。
// ②-2：用 tagManager.tagValueChanged 信号订阅替代轮询；初始值由 Component.onCompleted 拉取一次。
// bindingModels：sourceRef -> targetProperty。缺省为空，真实绑定由宿主（Inspector）注入；
// 未注入时组件保持默认态，不引用任何不存在的 Tag，避免悬空绑定。
// 属性词汇必须与资产 bindableProperties 完全一致，否则在 Runtime 静默丢弃。
Item {
    id: root
    property string title: "储罐"
    property string medium: ""
    property bool hasAlarm: false
    property var level: 0
    property var temperature: 0
    property var capacity: 0
    readonly property bool alarm: hasAlarm === true || hasAlarm === "报警"
    readonly property real levelPct: (level !== undefined && level !== null) ? Math.max(0, Math.min(100, parseFloat(level))) : 0
    property var bindingModels: [
        { sourceRef: "level", targetProperty: "level" },
        { sourceRef: "temperature", targetProperty: "temperature" },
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
                height: Math.max(54, parent.height - 64)
                Rectangle {
                    anchors.fill: parent
                    radius: 6
                    color: HyTokens.surfacePanelAlt
                    border.width: 1
                    border.color: HyTokens.borderSubtle
                    clip: true
                    Rectangle {
                        anchors.bottom: parent.bottom
                        anchors.left: parent.left
                        anchors.right: parent.right
                        height: Math.max(0, parent.height * root.levelPct / 100)
                        color: root.alarm ? HyTokens.stateCritical : HyTokens.brandPrimary
                        opacity: 0.5
                    }
                }
                Text {
                    anchors.centerIn: parent
                    text: (root.level !== undefined && root.level !== null ? root.level : "--") + " %"
                    color: HyTokens.textPrimary
                    font.pixelSize: 14
                    font.bold: true
                }
            }
            Text {
                text: (root.temperature !== undefined && root.temperature !== null ? root.temperature : "--") + " ℃ · " + (root.alarm ? "报警" : "正常")
                color: root.alarm ? HyTokens.stateCritical : HyTokens.stateGood
                font.pixelSize: 11
            }
        }
    }
}
