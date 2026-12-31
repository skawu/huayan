pragma ComponentBehavior: Bound
import QtQuick
import "../presentation" as ModernComponents
import "../presentation/HyModernPresentation.js" as Modern
import "HyStatusSemantics.js" as Status

Item {
    id: root
    objectName: "industrialStateBadge"
    implicitWidth: 200
    implicitHeight: 56
    readonly property string modernPresentationKind: "state-badge"
    property string label: "设备状态"
    property bool showLabel: true
    property var state: undefined
    property string appearancePalette: "graphite"
    property bool designPreview: false
    property bool offlinePreview: false
    property var boundProperties: ({})
    property int tagQuality: 2
    property string tagFreshness: "never-observed"
    property string tagConnectivity: "unknown"
    property bool bindingEvaluationFailed: false
    property string tagObservationOrigin: "unobserved"
    readonly property bool trustedReading: !designPreview && !offlinePreview && !bindingEvaluationFailed
        && tagObservationOrigin === "communication" && tagFreshness === "fresh" && tagQuality === 0 && tagConnectivity === "connected"
        && !!boundProperties && boundProperties.state === true && typeof state === "string" && Status.normalized(state) !== "unknown"
    readonly property var authoredPalette: Modern.palette(appearancePalette)
    readonly property bool validPalette: authoredPalette !== null
    readonly property var visualPalette: authoredPalette || Modern.palette("high-contrast")
    readonly property var presentation: {
        if (!validPalette) return { state: "warning", tone: "critical", text: "配色无效" }
        if (offlinePreview) return { state: "offline", tone: "neutral", text: "离线预览 · 无观测" }
        if (designPreview) {
            if (state === undefined || state === null || state === "") return { state: "unknown", tone: "neutral", text: "设计态 · 无观测" }
            const p = Status.configured(state)
            return { state: p.state, tone: p.tone, text: "设计 · " + p.text }
        }
        if (!boundProperties || boundProperties.state !== true) return { state: "unknown", tone: "neutral", text: "无状态绑定" }
        if (tagFreshness !== "fresh" || tagConnectivity !== "connected" || tagQuality !== 0 || bindingEvaluationFailed)
            return Modern.originPresentation(tagObservationOrigin, Status.sample(undefined, tagFreshness, tagQuality, tagConnectivity, bindingEvaluationFailed))
        if (!Modern.originQualified(tagObservationOrigin))
            return Modern.originPresentation(tagObservationOrigin, { state: "unknown", tone: "warning", text: "状态未验证" })
        return Modern.originPresentation(tagObservationOrigin, Status.sample(state, tagFreshness, tagQuality, tagConnectivity, bindingEvaluationFailed))
    }
    readonly property string statusText: presentation.text
    readonly property color stateInk: Modern.tone(visualPalette, presentation.tone)
    readonly property string stateGlyph: Modern.glyph(presentation)
    clip: true
    Accessible.role: Accessible.StaticText
    Accessible.name: (showLabel ? label + "，" : "") + statusText
    Rectangle {
        anchors.fill: parent
        radius: 4
        color: root.visualPalette.surface
        border.color: root.visualPalette.border
        border.width: 1
    }
    Row {
        anchors.fill: parent
        anchors.leftMargin: 10; anchors.rightMargin: 10
        spacing: 10
        ModernComponents.HyModernStateMark {
            width: Math.min(26, parent.height - 6); height: width
            anchors.verticalCenter: parent.verticalCenter
            presentation: root.presentation
            foreground: root.stateInk
            surface: root.visualPalette.surface
        }
        Column {
            width: Math.max(0, parent.width - parent.spacing - Math.min(26, parent.height - 6))
            anchors.verticalCenter: parent.verticalCenter
            spacing: 1
            Text {
                objectName: "modernStateLabel"
                visible: root.showLabel && root.label.length > 0
                width: parent.width
                height: visible ? Math.min(17, root.height * 0.32) : 0
                text: root.label
                color: root.visualPalette.muted
                font.pixelSize: 14
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 10
                font.family: "Noto Sans SC"
                elide: Text.ElideRight
            }
            Text {
                objectName: "modernStateText"
                width: parent.width
                height: Math.min(24, root.height * 0.48)
                text: root.statusText
                color: root.stateInk
                font.pixelSize: 20
                minimumPixelSize: 12
                fontSizeMode: Text.HorizontalFit
                font.bold: true
                font.family: "Noto Sans SC"
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
            }
        }
    }
}
