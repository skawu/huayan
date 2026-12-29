pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem 1.0
import "qrc:/apps/common/qml/components/status/HyStatusSemantics.js" as StatusSemantics

// Designer live preview. Consume only the current state of the explicitly
// configured tag; never subscribe to example/demo tags or infer Good.
Item {
    id: root
    property string assetId: ""
    property string title: "状态灯"
    property string label: ""
    // Align live-preview API with HyStatusLight and the Designer preview:
    // this controls the descriptive label, not the operational status line.
    property bool showLabel: true
    // Compatibility properties are design configuration, not live samples.
    property bool on: false
    property string status: "unknown"
    property var state: undefined
    property var bindingModels: []

    // Exactly one enabled, value-path state binding is required. Unknown
    // transformations cannot be evaluated by this live-preview adapter.
    readonly property string stateTag: {
        const matches = (root.bindingModels || []).filter(m => m && (m.enabled === undefined || m.enabled === true)
                       && (m.targetProperty || m.property) === "state")
        if (matches.length !== 1)
            return ""
        const m = matches[0]
        if ((m.sourcePath && m.sourcePath !== "value") || m.transform || m.expression
                || m.transformExpression)
            return ""
        return String(m.sourceRef || m.source || m.tag || "")
    }
    QtObject { id: sampleCache; property var current: ({}) }
    function refreshState() {
        const service = typeof tagManager === "undefined" ? null : tagManager
        if (!root.stateTag || !service || typeof service.getTagCurrentState !== "function") {
            sampleCache.current = ({})
            return
        }
        try {
            const info = service.getTagCurrentState(root.stateTag)
            sampleCache.current = info && info.isValid !== false ? info : ({})
        } catch (_) {
            sampleCache.current = ({})
        }
    }

    onStateTagChanged: root.refreshState()
    onBindingModelsChanged: root.refreshState()
    Component.onCompleted: root.refreshState()

    Connections {
        target: (typeof tagManager !== "undefined") ? tagManager : null
        function onTagValueChanged(name, value) {
            if (name === root.stateTag) root.refreshState()
        }
        function onTagRuntimeStateChanged(name) {
            if (name === root.stateTag) root.refreshState()
        }
        function onTagQualityChanged(name, quality, qualityString) {
            if (name === root.stateTag) root.refreshState()
        }
        function onTagAdded(name) {
            if (name === root.stateTag) root.refreshState()
        }
        function onTagRemoved(name) {
            if (name === root.stateTag) sampleCache.current = ({})
        }
    }

    readonly property var presentation: {
        const info = sampleCache.current || {}
        const quality = String(info.sampleQuality || "").toLowerCase()
        const freshness = info.observation === "never-observed" ? "never-observed"
            : String(info.freshness || "").toLowerCase()
        return StatusSemantics.sample(info.value, freshness,
                                      quality === "good" ? 0 : quality === "bad" ? 1 : 2,
                                      String(info.connectivity || "").toLowerCase(), false)
    }
    readonly property string statusText: presentation.text
    readonly property color dotColor: presentation.tone === "good" ? HyTokens.authoredColor("stateGood")
        : presentation.tone === "warning" ? HyTokens.authoredColor("stateWarning")
        : presentation.tone === "critical" ? HyTokens.authoredColor("stateCritical") : HyTokens.authoredColor("textDisabled")

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: HyTokens.authoredColor("surfacePanel")
        border.width: 1
        border.color: root.presentation.tone === "critical" ? HyTokens.authoredColor("stateCritical")
                    : root.presentation.tone === "warning" ? HyTokens.authoredColor("stateWarning")
                    : HyTokens.authoredColor("borderSubtle")

        RowLayout {
            anchors.fill: parent
            anchors.margins: root.height <= 48 ? 4 : 10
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
                    color: HyTokens.authoredColor("textPrimary")
                    font.pixelSize: 12
                    font.bold: true
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
                Text {
                    objectName: "statusLightStateText"
                    text: root.statusText
                    color: root.dotColor
                    font.pixelSize: 11
                }
            }
        }
    }
}
