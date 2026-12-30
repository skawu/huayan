pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0
import "qrc:/apps/common/qml/components/status/HyStatusSemantics.js" as StatusSemantics

// Designer legacy live preview reads only explicitly bound canonical tag state.
 // No default demo subscription or assumption of a live observation.
Item {
    id: root
    property string assetId: ""
    property string title: "水泵"
    // 规范词汇（与资产 bindableProperties / 运行时 HyPump.qml 一致）。
    // Host configuration values are deliberately not live samples.
    property var dischargePressure: undefined
    property var flowRate: undefined
    property var isRunning: undefined
    property var hasAlarm: undefined
    property var currentState: -1
    property var bindingModels: []
    QtObject { id: samples; property var values: ({}) }
    function refresh(excludedTag) {
        const result = ({})
        const models = root.bindingModels || []
        const names = ["dischargePressure", "flowRate", "isRunning", "hasAlarm", "currentState"]
        for (const key of names) {
            const matches = models.filter(m => m && (m.enabled === undefined || m.enabled === true) && (m.targetProperty || m.property) === key)
            if (matches.length !== 1) continue
            const m = matches[0]
            if ((m.sourcePath && m.sourcePath !== "value") || m.transform || m.expression || m.transformExpression) continue
            const tag = String(m.sourceRef || m.source || m.tag || "")
            if (!tag || tag === excludedTag || typeof tagManager === "undefined" || !tagManager || typeof tagManager.getTagCurrentState !== "function") continue
            try {
                if (typeof tagManager.hasTag === "function" && !tagManager.hasTag(tag)) continue
                const sample = tagManager.getTagCurrentState(tag)
                if (sample && sample.isValid !== false) result[key] = sample
            } catch (_) {}
        }
        samples.values = result
    }
    function observed(key) {
        const row = samples.values[key]
        return row && row.observation !== "never-observed" && String(row.freshness || "").toLowerCase() === "fresh"
            && String(row.sampleQuality || "").toLowerCase() === "good" && String(row.connectivity || "").toLowerCase() === "connected"
            ? row.value : undefined
    }
    readonly property var presentation: {
        const values = samples.values || {}
        // Status must not be inferred from pressure / flow readings.
        const alarm = root.observed("hasAlarm"), running = root.observed("isRunning"), state = root.observed("currentState")
        for (const name of ["isRunning", "hasAlarm", "currentState"]) {
            const row = values[name]
            if (!row) continue
            const freshness = row.observation === "never-observed" ? "never-observed" : String(row.freshness || "").toLowerCase()
            const quality = String(row.sampleQuality || "").toLowerCase()
            const connectivity = String(row.connectivity || "").toLowerCase()
            if (freshness !== "fresh" || quality !== "good" || connectivity !== "connected")
                return StatusSemantics.sample(undefined, freshness, quality === "good" ? 0 : quality === "bad" ? 1 : 2, connectivity, false)
        }
        return StatusSemantics.device("pump", undefined, alarm, running, state)
    }
    readonly property string statusText: presentation.text
    readonly property color statusColor: presentation.tone === "good" ? HyTokens.authoredColor("stateGood")
        : presentation.tone === "critical" ? HyTokens.authoredColor("stateCritical") : presentation.tone === "warning" ? HyTokens.authoredColor("stateWarning") : HyTokens.authoredColor("textSecondary")
    readonly property bool fault: presentation.state === "alarm"
    readonly property bool warning: presentation.state === "warning"
    readonly property var observedPressure: observed("dischargePressure")
    readonly property var observedFlow: observed("flowRate")
    onBindingModelsChanged: root.refresh("")
    Component.onCompleted: root.refresh("")
    Connections {
        target: typeof tagManager === "undefined" ? null : tagManager
        function onTagValueChanged(name, value) { root.refresh("") }
        function onTagRuntimeStateChanged(name) { root.refresh("") }
        function onTagQualityChanged(name, quality, qualityString) { root.refresh("") }
        function onTagAdded(name) { root.refresh("") }
        function onTagRemoved(name) { root.refresh(name) }
    }

    Rectangle {
        anchors.fill: parent
        radius: 12
        color: HyTokens.authoredColor("surfacePanel")
        border.width: 1
        border.color: root.fault ? HyTokens.authoredColor("stateCritical")
                      : root.warning ? HyTokens.authoredColor("stateWarning") : HyTokens.authoredColor("borderSubtle")

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 4
            Text { text: root.title; color: HyTokens.authoredColor("textPrimary"); font.pixelSize: 13; font.bold: true }
            Text {
                objectName: "pumpLiveStatusText"
                text: root.statusText
                color: root.statusColor
                font.pixelSize: 12
            }
            Text { text: "压力 " + (StatusSemantics.finiteNumber(root.observedPressure) ? root.observedPressure : "—") + " MPa"; color: HyTokens.authoredColor("brandPrimary"); font.pixelSize: 13 }
            Text { text: "流量 " + (StatusSemantics.finiteNumber(root.observedFlow) ? root.observedFlow : "—") + " m³/h"; color: HyTokens.authoredColor("brandPrimary"); font.pixelSize: 13 }
            Text {
                text: "采集状态 · " + root.statusText
                color: root.statusColor
                font.pixelSize: 11
            }
        }
    }
}
