pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.Online 1.0

/// @brief 在线模式 runtime 状态总览面板。
///
/// 显示已发现的 runtime 服务列表、在线状态、版本信息。
import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: root

    property color panelColor: tokens.colorBgBase
    property color borderColor: tokens.pageSurfacePanelRaised
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextSecondary
    property color accentColor: tokens.pageAccentStrong
    property color dangerColor: tokens.pageDanger
    property string headingFontFamily: "Segoe UI"
    property string monoFontFamily: "Consolas"

    color: panelColor
    radius: 8
    border.width: 1
    border.color: borderColor

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 16

        // ── 标题行 ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "Runtime 服务"
                color: inkColor
                font.pixelSize: 15
                font.bold: true
                font.family: root.headingFontFamily
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                Layout.preferredWidth: 10
                Layout.preferredHeight: 10
                radius: 5
                color: OnlineConfigManager.runtimeOnline ? root.accentColor : root.dangerColor
            }

            Text {
                text: OnlineConfigManager.runtimeOnline ? "在线" : "离线"
                color: OnlineConfigManager.runtimeOnline ? root.accentColor : root.dangerColor
                font.pixelSize: 12
                font.family: root.monoFontFamily
            }
        }

        // ── 操作按钮 ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Button {
                id: scanBtn
                text: "扫描 Runtime"
                implicitHeight: 30
                implicitWidth: 120

                contentItem: Text {
                    text: scanBtn.text
                    color: tokens.pageTextPrimary
                    font.pixelSize: 12
                    font.family: root.headingFontFamily
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                background: Rectangle {
                    color: tokens.pageSurfacePanelRaised
                    radius: 4
                }

                onClicked: {
                    OnlineConfigManager.scanRuntimes()
                }
            }

            Button {
                id: refreshBtn
                text: "刷新状态"
                implicitHeight: 30
                implicitWidth: 100

                contentItem: Text {
                    text: refreshBtn.text
                    color: tokens.pageTextPrimary
                    font.pixelSize: 12
                    font.family: root.headingFontFamily
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                background: Rectangle {
                    color: tokens.pageSurfacePanelRaised
                    radius: 4
                }

                onClicked: {
                    OnlineConfigManager.requestRuntimeStatus()
                }
            }
        }

        // ── Runtime 列表 ──
        Text {
            text: "发现的服务"
            color: mutedInkColor
            font.pixelSize: 12
            font.family: root.headingFontFamily
            visible: runtimeList.count > 0
        }

        ListView {
            id: runtimeList
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 4
            clip: true
            visible: count > 0

            model: {
                var json = OnlineConfigManager.runtimeListJson
                if (json.length === 0) return []
                try {
                    var arr = JSON.parse(json)
                    return arr
                } catch (e) {
                    return []
                }
            }

            delegate: Rectangle {
                required property var modelData
                width: runtimeList.width
                height: 48
                radius: 6
                color: tokens.pageSurfaceDeep
                border.width: 1
                border.color: root.borderColor

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 8

                    Rectangle {
                        Layout.preferredWidth: 10
                        Layout.preferredHeight: 10
                        radius: 5
                        color: modelData.online ? root.accentColor : root.dangerColor
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Text {
                            text: modelData.name || ""
                            color: root.inkColor
                            font.pixelSize: 12
                            font.family: root.headingFontFamily
                            font.bold: true
                        }

                        Text {
                            text: (modelData.host || "") + ":" + (modelData.port || "") + "  v" + (modelData.version || "")
                            color: root.mutedInkColor
                            font.pixelSize: 10
                            font.family: root.monoFontFamily
                        }
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        OnlineConfigManager.setTargetRuntime(modelData.id)
                    }
                }
            }
        }

        // ── 空状态 ──
        Text {
            Layout.fillWidth: true
            Layout.fillHeight: true
            text: "尚未发现 Runtime 服务\n点击「扫描 Runtime」开始发现"
            color: mutedInkColor
            font.pixelSize: 12
            font.family: root.headingFontFamily
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            visible: runtimeList.count === 0
        }
    }
}
