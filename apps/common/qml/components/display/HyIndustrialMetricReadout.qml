pragma ComponentBehavior: Bound
import QtQuick
import "../presentation" as ModernComponents
import "../presentation/HyModernPresentation.js" as Modern
import "../status/HyStatusSemantics.js" as Status

// Shared visual for the new read-only instrument. The Runtime scene remains
// the single writer of observed values and quality. Preview only shows explicitly
// configured examples and never claims that a tag has been observed.
Item {
    id: root
    objectName: "industrialMetricReadout"
    implicitWidth: 256
    implicitHeight: 116
    readonly property string modernPresentationKind: "metric-readout"
    property string title: "指标读数"
    property string unit: ""
    property var value: undefined
    property var status: undefined
    property string appearancePalette: "graphite"
    property bool designPreview: false
    property bool offlinePreview: false
    property var boundProperties: ({})
    property int tagQuality: 2
    property string tagFreshness: "never-observed"
    property string tagConnectivity: "unknown"
    property bool bindingEvaluationFailed: false
    property string tagObservationOrigin: "unobserved"
    readonly property var authoredPalette: Modern.palette(appearancePalette)
    readonly property bool validPalette: authoredPalette !== null
    readonly property var visualPalette: authoredPalette || Modern.palette("high-contrast")
    readonly property bool eligibleReading: !designPreview && !offlinePreview && !bindingEvaluationFailed
        && tagFreshness === "fresh" && tagQuality === 0 && tagConnectivity === "connected"
        && !!boundProperties && boundProperties.value === true && Status.finiteNumber(value)
    readonly property bool trustedReading: eligibleReading && tagObservationOrigin === "communication"
    readonly property bool simulatedReading: eligibleReading && tagObservationOrigin === "simulation"
    readonly property bool configuredReading: designPreview && !offlinePreview && Status.finiteNumber(value)
    readonly property string displayedValue: validPalette && (trustedReading || simulatedReading || configuredReading) ? String(value) : "—"
    readonly property var presentation: {
        if (!validPalette) return { state: "warning", tone: "critical", text: "配色无效" }
        if (offlinePreview) return { state: "offline", tone: "neutral", text: "离线预览 · 无观测" }
        if (designPreview) {
            if (status !== undefined && status !== null && status !== "") {
                const configured = Status.configured(status)
                return { state: configured.state, tone: configured.tone, text: "设计 · " + configured.text }
            }
            return { state: "unknown", tone: "neutral", text: configuredReading ? "设计配置 · 非现场" : "设计态 · 无观测" }
        }
        if (tagFreshness !== "fresh" || tagConnectivity !== "connected" || tagQuality !== 0 || bindingEvaluationFailed)
            return Modern.originPresentation(tagObservationOrigin, Status.sample(undefined, tagFreshness, tagQuality, tagConnectivity, bindingEvaluationFailed))
        if (!boundProperties || boundProperties.value !== true) return { state: "unknown", tone: "neutral", text: "未配置数值绑定" }
        if (!Modern.originQualified(tagObservationOrigin))
            return Modern.originPresentation(tagObservationOrigin, { state: "unknown", tone: "warning", text: "数值未验证" })
        if (!Status.finiteNumber(value)) return Modern.originPresentation(tagObservationOrigin, { state: "unknown", tone: "warning", text: "数值无效" })
        if (boundProperties.status === true) return Modern.originPresentation(tagObservationOrigin, Status.sample(status, tagFreshness, tagQuality, tagConnectivity, bindingEvaluationFailed))
        return Modern.originPresentation(tagObservationOrigin, { state: "unknown", tone: "neutral", text: "状态未配置" })
    }
    readonly property string statusText: presentation.text
    readonly property color stateInk: Modern.tone(visualPalette, presentation.tone)
    clip: true
    Accessible.role: Accessible.StaticText
    Accessible.name: title + "，" + displayedValue + " " + unit + "，" + statusText

    Rectangle {
        anchors.fill: parent
        color: root.visualPalette.surface
        border.color: root.visualPalette.border
        border.width: 1
        radius: 4
    }
    Rectangle {
        x: 1; y: 1; width: 3; height: Math.max(0, root.height - 2)
        color: root.visualPalette.accent
    }
    Item {
        anchors.fill: parent
        anchors.leftMargin: 12; anchors.rightMargin: 10
        anchors.topMargin: 7; anchors.bottomMargin: 6
        Text {
            id: heading
            objectName: "modernMetricTitle"
            width: parent.width
            height: Math.min(20, parent.height * 0.23)
            text: root.title
            color: root.visualPalette.text
            font.pixelSize: 18
            font.bold: true
            font.family: "Noto Sans SC"
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }
        Text {
            id: valueText
            objectName: "modernMetricValue"
            anchors.top: heading.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            height: Math.max(0, parent.height - heading.height - quality.height - unitText.height - 3)
            text: root.displayedValue
            color: root.visualPalette.accent
            font.pixelSize: 32
            minimumPixelSize: 14
            fontSizeMode: Text.Fit
            font.bold: true
            font.family: "Noto Sans SC"
            verticalAlignment: Text.AlignVCenter
        }
        Text {
            id: unitText
            objectName: "modernMetricUnit"
            anchors.top: valueText.bottom
            width: parent.width
            height: root.unit.length > 0 ? Math.min(17, parent.height * 0.20) : 0
            text: root.unit
            color: root.visualPalette.text
            font.pixelSize: 14
            minimumPixelSize: 10
            fontSizeMode: Text.HorizontalFit
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
        Row {
            id: quality
            anchors.bottom: parent.bottom
            width: parent.width
            height: Math.min(22, parent.height * 0.28)
            spacing: 6
            ModernComponents.HyModernStateMark {
                width: quality.height; height: quality.height
                presentation: root.presentation
                foreground: root.stateInk
                surface: root.visualPalette.surface
            }
            Text {
                objectName: "modernMetricStatus"
                width: Math.max(0, parent.width - quality.height - parent.spacing)
                height: quality.height
                text: root.statusText
                color: root.stateInk
                font.pixelSize: 14
                minimumPixelSize: 10
                fontSizeMode: Text.HorizontalFit
                font.family: "Noto Sans SC"
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
            }
        }
    }
}
