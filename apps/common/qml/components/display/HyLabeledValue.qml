pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"

Rectangle {
    id: root

    property string label: "字段"
    property string value: "--"
    property string unit: ""
    property string status: "normal"
    property bool emphasis: false
    // Runtime sample state, projected by HyRuntimeScene from bindingModels.sourceRef.
    // Design-time defaults stay visible in Designer previews; Runtime never lets
    // them masquerade as a live Good measurement.
    property int tagQuality: 0
    property string tagFreshness: "never-observed"
    property color panelColor: HyThemeTokens.colorBgBase
    property color lineColor: HyThemeTokens.pageSurfacePanelRaised
    property color labelColor: HyThemeTokens.pageTextMuted
    property color valueColor: emphasis ? "#ffffff" : HyThemeTokens.pageTextPrimary
    property color unitColor: HyThemeTokens.pageAccentCyan
    readonly property color statusColor: {
        if (status === "alarm") {
            return HyThemeTokens.pageDangerSoft
        }
        if (status === "warning") {
            return HyThemeTokens.pageWarning
        }
        return HyThemeTokens.pageSuccess
    }
    readonly property bool __hasObservedValue:
        tagFreshness === "fresh" || tagFreshness === "stale"
    readonly property string __displayValue: __hasObservedValue ? value : "—"
    readonly property bool __statusVisible:
        tagFreshness === "fresh" && tagQuality === 0 && status.length > 0
    readonly property string __qualityLabel:
        tagFreshness === "never-observed" ? "无数据" :
        tagFreshness === "stale" ? "陈旧" :
        tagQuality === 0 ? "Good" :
        tagQuality === 1 ? "BAD" : "Uncertain"
    readonly property color __qualityColor:
        tagFreshness === "never-observed" ? HyThemeTokens.colorTextSecondary :
        tagFreshness === "stale" ? HyThemeTokens.pageWarning :
        tagQuality === 0 ? HyThemeTokens.pageSuccess :
        tagQuality === 1 ? HyThemeTokens.pageDangerSoft : HyThemeTokens.pageWarning
    readonly property color __effectiveStatusColor:
        tagFreshness === "never-observed" ? HyThemeTokens.colorTextSecondary :
        tagFreshness === "stale" ? HyThemeTokens.pageWarning :
        tagQuality === 1 ? HyThemeTokens.pageDangerSoft :
        tagQuality === 2 ? HyThemeTokens.pageWarning : statusColor

    radius: 10
    color: panelColor
    border.width: 1
    border.color: lineColor

    Rectangle {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 4
        width: qualityBadgeText.width + 10
        height: 14
        radius: 7
        color: root.__qualityColor
        opacity: 0.9
        Text {
            id: qualityBadgeText
            anchors.centerIn: parent
            text: root.__qualityLabel
            color: "white"
            font.pixelSize: 8
            font.bold: true
        }
    }

    Row {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        Text {
            width: Math.max(parent.width * 0.36, 90)
            anchors.verticalCenter: parent.verticalCenter
            text: root.label
            color: root.labelColor
            font.pixelSize: 12
            elide: Text.ElideRight
        }

        Text {
            width: Math.max(parent.width * 0.42, 80)
            anchors.verticalCenter: parent.verticalCenter
            text: root.__displayValue
            color: root.valueColor
            font.pixelSize: emphasis ? 16 : 14
            font.bold: true
            horizontalAlignment: Text.AlignRight
            elide: Text.ElideRight
        }

        Text {
            visible: root.unit.length > 0
            width: 48
            anchors.verticalCenter: parent.verticalCenter
            text: root.unit
            color: root.unitColor
            font.pixelSize: 11
            horizontalAlignment: Text.AlignRight
            elide: Text.ElideRight
        }

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 8
            height: 8
            radius: 4
            color: root.__effectiveStatusColor
            visible: root.__statusVisible
        }
    }
}
