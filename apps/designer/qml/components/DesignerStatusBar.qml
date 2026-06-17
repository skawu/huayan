pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.Online 1.0

Rectangle {
    id: root

    property string currentTool: "select"
    property int canvasZoom: 100
    property string currentPageTitle: ""
    property string currentPageTemplateLabel: ""
    property string selectedLibraryLabel: ""
    property string selectedObjectSummary: ""
    property bool projectDirty: false
    property bool hasProject: false
    property string statusMessage: ""
    property string monoFontFamily: "Consolas"
    /// 当前是否为在线模式
    property bool modeOnline: false

    height: 28
    color: "#0b1219"
    border.width: 1
    border.color: "#162633"

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        spacing: 12

        Label { text: root.currentTool === "select" ? "模式  选择" : "模式  平移"; color: "#dce7ef"; font.pixelSize: 11; font.family: root.monoFontFamily }
        Label { text: "缩放  " + root.canvasZoom + "%"; color: "#9fb3c8"; font.pixelSize: 11; font.family: root.monoFontFamily }
        Label { text: "页面  " + (root.hasProject ? root.currentPageTitle : "无工程"); color: root.hasProject ? "#9fb3c8" : "#ffb24d"; font.pixelSize: 11; font.family: root.monoFontFamily }
        Label { text: "模板  " + (root.hasProject ? root.currentPageTemplateLabel : "-"); color: "#9fb3c8"; font.pixelSize: 11; font.family: root.monoFontFamily }
        Label { text: "插入  " + (root.selectedLibraryLabel.length > 0 ? root.selectedLibraryLabel : "无"); color: "#9fb3c8"; font.pixelSize: 11; font.family: root.monoFontFamily }
        Label { text: "选中  " + root.selectedObjectSummary; color: "#9fb3c8"; font.pixelSize: 11; font.family: root.monoFontFamily }
        Item { Layout.fillWidth: true }

        // ── Online mode connection indicator ──
        Rectangle {
            id: onlineIndicator
            visible: root.modeOnline
            width: 8
            height: 8
            radius: 4
            color: {
                switch (MqttConnectionManager.connectionState) {
                case 2: return "#7dd3a7"   // Connected
                case 1: return "#fbbf24"   // Connecting
                default: return "#ef4444"   // Disconnected
                }
            }
        }

        Label {
            visible: root.modeOnline
            text: {
                if (MqttConnectionManager.connectionState === 2) return "在线"
                if (MqttConnectionManager.connectionState === 1) return "连接中"
                return "离线"
            }
            color: {
                if (MqttConnectionManager.connectionState === 2) return "#7dd3a7"
                if (MqttConnectionManager.connectionState === 1) return "#fbbf24"
                return "#ef4444"
            }
            font.pixelSize: 10
            font.family: root.monoFontFamily
        }

        Label { text: root.hasProject ? (root.projectDirty ? "未保存" : "已保存") : "无工程"; color: root.hasProject ? (root.projectDirty ? "#fbbf24" : "#7dd3a7") : "#ffb24d"; font.pixelSize: 11; font.bold: true; font.family: root.monoFontFamily }
        Label { text: root.statusMessage; color: "#dce7ef"; font.pixelSize: 11; font.family: root.monoFontFamily }
    }
}
