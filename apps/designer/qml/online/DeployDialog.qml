pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.Online 1.0

/// @brief 项目部署对话框。
///
/// 选择目标 runtime 并部署当前 project。
import "../../../common/qml/theme" as SharedTokens
Dialog {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: root

    property color panelColor: tokens.pageSurfaceDeep
    property color borderColor: tokens.pageSurfacePanelRaised
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextSecondary
    property color accentColor: tokens.pageAccentStrong
    property color dangerColor: tokens.pageDanger
    property string headingFontFamily: "Segoe UI"
    property string monoFontFamily: "Consolas"
    /// 当前打开的 project JSON 字符串
    property string projectJson: ""

    title: "部署项目到 Runtime"
    modal: true
    width: 480
    height: 380
    x: (parent.width - width) / 2
    y: (parent.height - height) / 2

    background: Rectangle {
        color: root.panelColor
        radius: 8
        border.width: 1
        border.color: root.borderColor
    }

    header: Rectangle {
        height: 40
        color: tokens.pageSurfaceDeep
        radius: 8

        Text {
            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            text: root.title
            color: root.inkColor
            font.pixelSize: 14
            font.bold: true
            font.family: root.headingFontFamily
        }
    }

    contentItem: ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        // ── Runtime 选择 ──
        Text {
            text: "选择目标 Runtime"
            color: root.mutedInkColor
            font.pixelSize: 12
            font.family: root.headingFontFamily
        }

        ListView {
            id: runtimeSelectList
            Layout.fillWidth: true
            Layout.preferredHeight: 120
            spacing: 4
            clip: true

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
                width: runtimeSelectList.width
                height: 40
                radius: 6
                color: tokens.pageSurfaceDeep
                border.width: 1
                border.color: root.borderColor

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 8

                    RadioButton {
                        id: radio
                        checked: modelData.id === selectedRuntimeId
                        onCheckedChanged: {
                            if (checked) selectedRuntimeId = modelData.id
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Text {
                            text: modelData.name || ""
                            color: root.inkColor
                            font.pixelSize: 12
                            font.family: root.headingFontFamily
                        }

                        Text {
                            text: (modelData.host || "") + ":" + (modelData.port || "")
                            color: root.mutedInkColor
                            font.pixelSize: 10
                            font.family: root.monoFontFamily
                        }
                    }

                    Rectangle {
                        Layout.preferredWidth: 8
                        Layout.preferredHeight: 8
                        radius: 4
                        color: modelData.online ? root.accentColor : root.dangerColor
                    }
                }
            }
        }

        // ── 空状态 ──
        Text {
            Layout.fillWidth: true
            text: "未发现 Runtime 服务。请先在 Runtime Status 面板中扫描。"
            color: root.mutedInkColor
            font.pixelSize: 11
            font.family: root.headingFontFamily
            horizontalAlignment: Text.AlignHCenter
            visible: runtimeSelectList.count === 0
        }

        // ── 部署状态 ──
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: root.borderColor
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Rectangle {
                Layout.preferredWidth: 10
                Layout.preferredHeight: 10
                radius: 5
                color: {
                    switch (OnlineConfigManager.deployState) {
                    case 0: return root.mutedInkColor  // Idle
                    case 1: return root.accentColor    // Deploying
                    case 2: return root.accentColor    // Success
                    case 3: return root.dangerColor    // Failed
                    default: return root.mutedInkColor
                    }
                }
            }

            Text {
                text: {
                    switch (OnlineConfigManager.deployState) {
                    case 0: return "就绪"
                    case 1: return "正在部署..."
                    case 2: return "部署成功"
                    case 3: return "部署失败"
                    default: return "未知"
                    }
                }
                color: root.inkColor
                font.pixelSize: 11
                font.family: root.monoFontFamily
            }

            Text {
                Layout.fillWidth: true
                text: OnlineConfigManager.deployMessage
                color: root.mutedInkColor
                font.pixelSize: 10
                font.family: root.monoFontFamily
                wrapMode: Text.WordWrap
            }
        }

        Item { Layout.fillHeight: true }

        // ── 操作按钮 ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Layout.alignment: Qt.AlignRight

            Button {
                id: cancelBtn
                text: "取消"
                implicitHeight: 30
                implicitWidth: 80

                contentItem: Text {
                    text: cancelBtn.text
                    color: tokens.pageTextPrimary
                    font.pixelSize: 12
                    font.family: root.headingFontFamily
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                background: Rectangle {
                    color: tokens.pageSurfaceRaised
                    radius: 4
                    border.width: 1
                    border.color: root.borderColor
                }

                onClicked: root.close()
            }

            Button {
                id: deployBtn
                text: "部署"
                implicitHeight: 30
                implicitWidth: 100

                enabled: selectedRuntimeId.length > 0 && OnlineConfigManager.deployState !== 1

                contentItem: Text {
                    text: deployBtn.text
                    color: deployBtn.enabled ? tokens.pageTextPrimary : tokens.pageTextNeutral
                    font.pixelSize: 12
                    font.family: root.headingFontFamily
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                background: Rectangle {
                    color: deployBtn.enabled ? root.accentColor : tokens.pageSurfaceRaised
                    radius: 4
                }

                onClicked: {
                    if (selectedRuntimeId.length > 0 && root.projectJson.length > 0) {
                        OnlineConfigManager.setTargetRuntime(selectedRuntimeId)
                        OnlineConfigManager.deployProject(root.projectJson)
                    }
                }
            }
        }
    }

    // ── 内部状态 ──
    property string selectedRuntimeId: ""
}
