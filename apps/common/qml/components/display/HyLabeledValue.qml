pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: root

    property string label: "字段"
    property string value: "--"
    property string unit: ""
    property string status: "normal"
    property bool emphasis: false
    property color panelColor: ThemeTokens.colorBgBase
    property color lineColor: ThemeTokens.pageSurfacePanelRaised
    property color labelColor: ThemeTokens.pageTextMuted
    property color valueColor: emphasis ? "#ffffff" : ThemeTokens.pageTextPrimary
    property color unitColor: ThemeTokens.pageAccentCyan
    readonly property color statusColor: {
        if (status === "alarm") {
            return ThemeTokens.pageDangerSoft
        }
        if (status === "warning") {
            return ThemeTokens.pageWarning
        }
        return ThemeTokens.pageSuccess
    }

    radius: 10
    color: panelColor
    border.width: 1
    border.color: lineColor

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
            text: root.value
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
            color: root.statusColor
            visible: root.status.length > 0
        }
    }
}
