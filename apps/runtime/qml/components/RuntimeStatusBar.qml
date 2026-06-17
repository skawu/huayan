pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property string status: "normal"
    property int alarmCount: 0
    property bool dataConnected: true
    property string projectName: ""
    property string currentPage: ""
    property color panelColor: "#0b1219"
    property color borderColor: "#162633"
    property color normalColor: "#4bd6a3"
    property color warningColor: "#ffb24d"
    property color errorColor: "#ff6f6f"
    property color offlineColor: "#6b7280"
    property color inkColor: "#dbe8f2"
    property color mutedInkColor: "#7e97ac"
    property string monoFontFamily: "Consolas"

    height: 28
    color: panelColor
    border.width: 1
    border.color: borderColor

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        spacing: 12

        RowLayout {
            spacing: 6

            Rectangle {
                implicitWidth: 8
                implicitHeight: 8
                radius: 4
                color: root.status === "error" ? root.errorColor
                    : root.status === "warning" ? root.warningColor
                    : root.dataConnected ? root.normalColor : root.offlineColor
            }

            Text {
                text: root.dataConnected ? (root.status === "error" ? "Error" : root.status === "warning" ? "Warning" : "Normal") : "Offline"
                color: root.status === "error" ? root.errorColor
                    : root.status === "warning" ? root.warningColor
                    : root.dataConnected ? root.normalColor : root.offlineColor
                font.pixelSize: 11
                font.bold: true
                font.family: root.monoFontFamily
            }

            Text {
                visible: !root.dataConnected
                text: "[Data Disconnected]"
                color: root.warningColor
                font.pixelSize: 11
                font.family: root.monoFontFamily
            }
        }

        Rectangle {
            implicitWidth: 1
            implicitHeight: 16
            color: borderColor
        }

        Label {
            text: "Project: " + (root.projectName.length > 0 ? root.projectName : "No Project")
            color: root.inkColor
            font.pixelSize: 11
            font.family: root.monoFontFamily
        }

        Label {
            text: "Page: " + (root.currentPage.length > 0 ? root.currentPage : "-")
            color: root.mutedInkColor
            font.pixelSize: 11
            font.family: root.monoFontFamily
        }

        Item { Layout.fillWidth: true }

        RowLayout {
            visible: root.alarmCount > 0
            spacing: 6

            Rectangle {
                implicitWidth: 20
                implicitHeight: 20
                radius: 6
                color: root.errorColor

                Text {
                    anchors.centerIn: parent
                    text: root.alarmCount > 99 ? "99+" : String(root.alarmCount)
                    color: "#ffffff"
                    font.pixelSize: 10
                    font.bold: true
                }
            }

            Text {
                text: "Active Alarms"
                color: root.errorColor
                font.pixelSize: 11
                font.family: root.monoFontFamily
            }
        }

        Text {
            text: "Ready"
            color: root.mutedInkColor
            font.pixelSize: 11
            font.family: root.monoFontFamily
        }
    }
}