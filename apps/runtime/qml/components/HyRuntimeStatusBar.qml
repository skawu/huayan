pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../theme" as Theme
Rectangle {
    property var tokens: Theme.HyDesignTokens
    id: root

    property string status: "normal"
    property int alarmCount: 0
    property bool dataConnected: true
    property string projectName: ""
    property string currentPage: ""
    // Provenance is a separate axis from connectivity: offline is not mock.
    property string dataSourceMode: "offline"
    property color panelColor: tokens.pageSurfaceDeep
    property color borderColor: tokens.shadowColorBase
    property color normalColor: tokens.pageSuccess
    property color warningColor: tokens.pageWarning
    property color errorColor: tokens.pageDangerSoft
    property color offlineColor: tokens.pageTextDim
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextMuted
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
                text: root.status === "error" ? "异常"
                    : root.status === "warning" ? "警告"
                    : root.dataSourceMode === "simulated" ? "模拟预览"
                    : root.dataConnected ? "在线" : "离线"
                color: root.status === "error" ? root.errorColor
                    : root.status === "warning" ? root.warningColor
                    : root.dataConnected ? root.normalColor : root.offlineColor
                font.pixelSize: 11
                font.bold: true
                font.family: root.monoFontFamily
            }

            Text {
                visible: !root.dataConnected && root.dataSourceMode !== "simulated"
                text: "未连接实时数据"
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
            text: "工程：" + (root.projectName.length > 0 ? root.projectName : "未加载")
            color: root.inkColor
            font.pixelSize: 11
            font.family: root.monoFontFamily
        }

        Label {
            text: "画面：" + (root.currentPage.length > 0 ? root.currentPage : "—")
            color: root.mutedInkColor
            font.pixelSize: 11
            font.family: root.monoFontFamily
        }

        // ── 数据来源诚实声明（设计态/模拟/在线只读，与连接态分离）──
        // AGENTS.md 硬规则：模拟数据必须醒目标记，不冒充真实运行。
        Rectangle {
            id: srcPill
            readonly property color srcColor: root.dataSourceMode === "simulated"
                ? tokens.pageWarning
                : root.dataSourceMode === "online-readonly" ? tokens.pageSuccess
                : tokens.pageTextMuted
            implicitWidth: dataSourceBadge.implicitWidth + 16
            implicitHeight: 18
            radius: 9
            color: tokens.pageSurfaceDeep
            border.color: srcPill.srcColor
            border.width: 1
            Text {
                id: dataSourceBadge
                objectName: "dataSourceBadge"
                anchors.centerIn: parent
                text: root.dataSourceMode === "simulated" ? "模拟数据 SIMULATED"
                    : root.dataSourceMode === "online-readonly" ? "在线只读 ONLINE-READONLY"
                    : root.dataSourceMode === "offline" ? "未连接实时数据 OFFLINE"
                    : "设计态 DESIGN"
                color: srcPill.srcColor
                font.pixelSize: 10
                font.bold: true
                font.family: root.monoFontFamily
            }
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
            text: root.dataSourceMode === "simulated" ? "示例预览"
                  : root.dataConnected ? "连接已建立 · 质量按点位判断"
                  : "等待数据源连接"
            color: root.mutedInkColor
            font.pixelSize: 11
            font.family: root.monoFontFamily
        }
    }
}