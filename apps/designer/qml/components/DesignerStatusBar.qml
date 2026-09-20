pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.Online 1.0

import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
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

    height: 30
    color: tokens.pageSurfaceDeep
    border.width: 1
    border.color: tokens.pageSurfaceRaised

    component StatusSeparator: Rectangle {
        Layout.preferredWidth: 1
        Layout.preferredHeight: 18
        color: tokens.colorBorder
    }

    component StatusLabel: Label {
        color: tokens.pageTextSecondary
        font.pixelSize: 11
        font.family: root.monoFontFamily
        verticalAlignment: Text.AlignVCenter
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        spacing: 12

        Label {
            text: root.hasProject ? "就绪" : "无工程"
            color: root.hasProject ? tokens.pageTextPrimary : tokens.pageWarning
            font.pixelSize: 11
            font.family: root.monoFontFamily
            font.bold: true
        }

        StatusSeparator {}

        StatusLabel { text: root.currentTool === "select" ? "模式: 选择" : "模式: 平移" }
        StatusLabel { text: "页面: " + (root.hasProject ? root.currentPageTitle : "-") }
        StatusLabel { text: "选中: " + (root.selectedObjectSummary.length > 0 ? root.selectedObjectSummary : "无") }

        Item { Layout.fillWidth: true }

        StatusLabel { text: "X: 842, Y: 312" }
        StatusSeparator {}
        StatusLabel { text: "网格: 10" }
        StatusSeparator {}
        StatusLabel { text: root.canvasZoom + "%" }
        StatusSeparator {}

        Rectangle {
            Layout.preferredWidth: 9
            Layout.preferredHeight: 9
            radius: 5
            color: tokens.colorSuccess
        }

        Label {
            text: "运行中(仿真)"
            color: tokens.pageSuccessSoft
            font.pixelSize: 11
            font.family: root.monoFontFamily
            font.bold: true
        }

        StatusSeparator {}

        // ── Online mode connection indicator ──
        Rectangle {
            id: onlineIndicator
            Layout.preferredWidth: 8
            Layout.preferredHeight: 8
            radius: 4
            color: {
                if (!root.modeOnline) return tokens.pageTextNeutral
                switch (MqttConnectionManager.connectionState) {
                case 2: return tokens.pageSuccessSoft   // Connected
                case 1: return tokens.pageWarningSoft   // Connecting
                default: return tokens.pageDanger   // Disconnected
                }
            }
        }

        Label {
            text: {
                if (!root.modeOnline) return "本地"
                if (MqttConnectionManager.connectionState === 2) return "在线"
                if (MqttConnectionManager.connectionState === 1) return "连接中"
                return "未连接"
            }
            color: {
                if (!root.modeOnline) return tokens.pageTextSecondary
                if (MqttConnectionManager.connectionState === 2) return tokens.pageSuccessSoft
                if (MqttConnectionManager.connectionState === 1) return tokens.pageWarningSoft
                return tokens.pageDanger
            }
            font.pixelSize: 11
            font.family: root.monoFontFamily
            font.bold: true
        }

        StatusSeparator {}

        Label {
            text: root.hasProject ? (root.projectDirty ? "未保存" : "已保存") : "无工程"
            color: root.hasProject ? (root.projectDirty ? tokens.pageWarningSoft : tokens.pageSuccessSoft) : tokens.pageWarning
            font.pixelSize: 11
            font.bold: true
            font.family: root.monoFontFamily
        }

        StatusLabel { text: root.statusMessage }
    }
}