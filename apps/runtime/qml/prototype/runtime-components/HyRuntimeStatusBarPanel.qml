pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../../designer/qml/prototype"

Rectangle {
    id: root

    property string systemTitle: "Huayan Runtime"
    property string regionTitle: "煤矿皮带运输系统"
    property string currentUser: "engineer"
    property string currentTime: "2026/06/24 10:24:36"
    property string statusText: "通信正常"
    property color statusColor: HyPrototypeTheme.success
    property string alarms: "报警 5"
    property color alarmColor: HyPrototypeTheme.warning

    Layout.fillWidth: true
    implicitHeight: 64
    color: HyPrototypeTheme.bgTopbar
    border.width: 1
    border.color: HyPrototypeTheme.border

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: HyPrototypeTheme.spacingLg
        anchors.rightMargin: HyPrototypeTheme.spacingLg
        spacing: HyPrototypeTheme.spacingLg

        Label {
            text: root.systemTitle
            color: HyPrototypeTheme.ink
            font.pixelSize: 22
            font.bold: true
            font.family: HyPrototypeTheme.headingFont
        }
        Label {
            text: root.regionTitle
            color: HyPrototypeTheme.highlight
            font.pixelSize: 16
            font.family: HyPrototypeTheme.headingFont
        }
        Item { Layout.fillWidth: true }

        StatusPill {
            text: root.statusText
            colorValue: root.statusColor
        }
        StatusPill {
            text: root.alarms
            colorValue: root.alarmColor
        }
        Label {
            text: root.currentUser
            color: HyPrototypeTheme.muted
            font.pixelSize: 13
            font.family: HyPrototypeTheme.bodyFont
        }
        Label {
            text: root.currentTime
            color: HyPrototypeTheme.ink
            font.pixelSize: 14
            font.family: HyPrototypeTheme.monoFont
        }
    }

    component StatusPill: Rectangle {
        property string text: ""
        property color colorValue: HyPrototypeTheme.success

        implicitWidth: Math.max(78, label.implicitWidth + 24)
        implicitHeight: 26
        radius: HyPrototypeTheme.radiusXl
        color: "#10283c"
        border.width: 1
        border.color: colorValue

        Text {
            id: label
            anchors.centerIn: parent
            text: parent.text
            color: parent.colorValue
            font.pixelSize: 12
            font.bold: true
            font.family: HyPrototypeTheme.bodyFont
        }

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            onEntered: parent.color = Qt.lighter(parent.color, 1.2)
            onExited: parent.color = "#10283c"
        }
    }
}
