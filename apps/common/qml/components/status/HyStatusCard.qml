pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"

Rectangle {
    id: root

    property string title: "状态卡"
    property string value: ""
    property string status: ""
    property string subtitle: ""
    property string severity: "normal"
    property string iconName: ""
    property color toneColor: HyThemeTokens.colorSuccess
    property color panelColor: HyThemeTokens.colorAccentSoft
    property color lineColor: HyThemeTokens.colorBorder
    property color textColor: HyThemeTokens.colorTextPrimary
    property color mutedTextColor: HyThemeTokens.statusText

    readonly property string statusText: status.length > 0 ? status : value

    readonly property color severityColor: {
        if (severity === "alarm" || severity === "danger")   return HyThemeTokens.colorDanger
        if (severity === "warning" || severity === "stopped") return HyThemeTokens.colorWarning
        if (severity === "disabled" || severity === "offline") return HyThemeTokens.statusText
        return toneColor
    }

    readonly property bool isActive: severity === "normal" || severity === "running"

    radius: 12
    color: panelColor
    border.width: 1
    border.color: lineColor

    Behavior on color { ColorAnimation { duration: 200 } }

    // Left accent bar
    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 4
        radius: 2
        anchors.topMargin: 12
        anchors.bottomMargin: 12
        color: root.severityColor
        Behavior on color { ColorAnimation { duration: 200 } }
    }

    // Status indicator dot (skill pattern: simple Rectangle + Behavior)
    Rectangle {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 14
        width: 10
        height: 10
        radius: 5
        color: root.severityColor
        opacity: root.isActive ? 1.0 : 0.5
        Behavior on color { ColorAnimation { duration: 200 } }
    }

    Column {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 8

        // Title row with optional icon
        Row {
            spacing: 8

            Text {
                text: root.iconName
                color: root.severityColor
                font.pixelSize: 14
                visible: root.iconName.length > 0
                anchors.verticalCenter: parent.verticalCenter
            }

            Text {
                text: root.title.toUpperCase()
                color: root.mutedTextColor
                font.pixelSize: 11
                font.family: "Noto Sans SC"
                font.letterSpacing: 1.4
                anchors.verticalCenter: parent.verticalCenter
            }
        }

        // Primary value (skill: 24pt bold)
        Text {
            text: root.statusText
            color: root.severityColor
            font.pixelSize: 24
            font.bold: true
            font.family: "Noto Sans SC"
        }

        // Subtitle
        Text {
            text: root.subtitle
            color: root.mutedTextColor
            font.pixelSize: 12
            font.family: "Noto Sans SC"
            wrapMode: Text.WordWrap
            visible: root.subtitle.length > 0
            lineHeight: 1.3
        }

        Item { height: 1; width: 1 }

        // Bottom severity bar
        Rectangle {
            width: parent.width * 0.5
            height: 3
            radius: 2
            color: root.severityColor
            opacity: 0.5
            Behavior on color { ColorAnimation { duration: 200 } }
        }
    }
}
