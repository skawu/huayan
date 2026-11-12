pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/// @brief MES 集成服务配置面板
///
/// 提供 MES 端点地址、API 密钥、轮询间隔配置，以及 Tag 映射管理
/// 和连接测试功能。遵循现有 Designer 面板设计规范。
import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: root

    property color panelColor: tokens.pageSurfaceDeep
    property color borderColor: tokens.pageSurfacePanelRaised
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextSecondary
    property color accentColor: tokens.pageAccentStrong
    property color dangerColor: tokens.pageDanger
    property color warningColor: tokens.colorWarning
    property string headingFontFamily: "Segoe UI"
    property string monoFontFamily: "Consolas"
    property int labelWidth: 120

    color: panelColor
    radius: 8
    border.width: 1
    border.color: borderColor

    // ── UI state ──
    property string mesEndpointUrl: "http://localhost:8085"
    property string mesApiKey: ""
    property int pollingInterval: 30
    property var mesTagMappings: []  // list of {tag_name, mes_field, data_type, description}

    // Connection state: 0=unknown, 1=connected, 2=error
    property int connectionState: 0
    property string connectionError: ""

    function testConnection() {
        // In a full implementation this would call POST /api/v1/test-connection
        console.log("HyMesConfigPanel: testConnection to", mesEndpointUrl)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 16

        // ── 标题 ──
        Text {
            text: "MES 集成配置"
            color: inkColor
            font.pixelSize: 15
            font.bold: true
            font.family: root.headingFontFamily
        }

        // ── MES 端点地址 ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "端点地址"
                color: mutedInkColor
                font.pixelSize: 12
                font.family: root.monoFontFamily
                Layout.preferredWidth: root.labelWidth
                verticalAlignment: Text.AlignVCenter
            }

            TextField {
                id: urlInput
                Layout.fillWidth: true
                implicitHeight: 32
                placeholderText: "http://mes-server:8080"
                text: root.mesEndpointUrl
                color: inkColor
                placeholderTextColor: mutedInkColor
                font.pixelSize: 12
                font.family: root.monoFontFamily
                background: Rectangle {
                    color: tokens.pageSurfaceDeep
                    radius: 4
                    border.width: 1
                    border.color: urlInput.activeFocus ? root.accentColor : root.borderColor
                }
                onEditingFinished: {
                    root.mesEndpointUrl = text
                }
            }

            // ── 连接状态指示灯 ──
            Rectangle {
                Layout.preferredWidth: 10
                Layout.preferredHeight: 10
                radius: 5
                color: {
                    switch (root.connectionState) {
                    case 1: return root.accentColor
                    case 2: return root.dangerColor
                    default: return root.mutedInkColor
                    }
                }
            }

            Button {
                id: testBtn
                text: "测试"
                implicitHeight: 30
                implicitWidth: 60
                contentItem: Text {
                    text: testBtn.text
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
                onClicked: root.testConnection()
            }
        }

        // ── API 密钥 ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "API 密钥"
                color: mutedInkColor
                font.pixelSize: 12
                font.family: root.monoFontFamily
                Layout.preferredWidth: root.labelWidth
                verticalAlignment: Text.AlignVCenter
            }

            TextField {
                id: apiKeyInput
                Layout.fillWidth: true
                implicitHeight: 32
                placeholderText: "(可选) 输入 MES API 密钥"
                text: root.mesApiKey
                color: inkColor
                placeholderTextColor: mutedInkColor
                font.pixelSize: 12
                font.family: root.monoFontFamily
                echoMode: TextInput.Password
                background: Rectangle {
                    color: tokens.pageSurfaceDeep
                    radius: 4
                    border.width: 1
                    border.color: apiKeyInput.activeFocus ? root.accentColor : root.borderColor
                }
                onEditingFinished: {
                    root.mesApiKey = text
                }
            }
        }

        // ── 轮询间隔 ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "轮询间隔"
                color: mutedInkColor
                font.pixelSize: 12
                font.family: root.monoFontFamily
                Layout.preferredWidth: root.labelWidth
                verticalAlignment: Text.AlignVCenter
            }

            SpinBox {
                id: pollingSpinBox
                Layout.preferredWidth: 120
                implicitHeight: 32
                from: 5
                to: 300
                stepSize: 5
                value: root.pollingInterval
                editable: true

                contentItem: Text {
                    text: pollingSpinBox.textValue + " 秒"
                    color: inkColor
                    font.pixelSize: 12
                    font.family: root.monoFontFamily
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 8
                }

                background: Rectangle {
                    color: tokens.pageSurfaceDeep
                    radius: 4
                    border.width: 1
                    border.color: pollingSpinBox.activeFocus ? root.accentColor : root.borderColor
                }

                onValueChanged: {
                    root.pollingInterval = value
                }
            }

            Item { Layout.fillWidth: true }
        }

        // ── Tag 映射表格标题 ──
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 28
            color: tokens.pageSurfaceDeep
            radius: 4

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                spacing: 4

                Text {
                    text: "Tag ↔ MES 字段映射"
                    color: inkColor
                    font.pixelSize: 12
                    font.bold: true
                    font.family: root.headingFontFamily
                    Layout.fillWidth: true
                    verticalAlignment: Text.AlignVCenter
                }

                Button {
                    id: addMappingBtn
                    text: "+ 添加"
                    implicitHeight: 22
                    implicitWidth: 60
                    contentItem: Text {
                        text: addMappingBtn.text
                        color: tokens.pageTextPrimary
                        font.pixelSize: 11
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        color: root.accentColor
                        radius: 3
                    }
                    onClicked: {
                        console.log("HyMesConfigPanel: add mapping")
                    }
                }
            }
        }

        // ── 映射列表 ──
        ListView {
            id: mappingList
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: root.mesTagMappings
            spacing: 4

            delegate: Rectangle {
                width: mappingList.width
                height: 48
                color: tokens.pageSurfaceDeep
                radius: 4
                border.width: 1
                border.color: root.borderColor

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 8

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        Text {
                            text: (modelData ? modelData.tag_name : "") + " → " + (modelData ? modelData.mes_field : "")
                            color: inkColor
                            font.pixelSize: 11
                            font.family: root.monoFontFamily
                        }

                        Text {
                            text: "类型: " + (modelData ? modelData.data_type : "") + (modelData && modelData.description ? " | " + modelData.description : "")
                            color: mutedInkColor
                            font.pixelSize: 10
                            font.family: root.monoFontFamily
                            elide: Text.ElideRight
                        }
                    }

                    Button {
                        id: delBtn
                        text: "✕"
                        implicitHeight: 22
                        implicitWidth: 24
                        contentItem: Text {
                            text: delBtn.text
                            color: root.dangerColor
                            font.pixelSize: 11
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        background: Rectangle {
                            color: tokens.pageSurfaceDeep
                            radius: 3
                            border.width: 1
                            border.color: root.dangerColor
                        }
                        onClicked: {
                            console.log("HyMesConfigPanel: delete mapping", index)
                        }
                    }
                }
            }

            // Empty state
            Text {
                anchors.centerIn: parent
                text: "暂无 Tag 映射\n点击「+ 添加」创建"
                color: root.mutedInkColor
                font.pixelSize: 11
                font.family: root.monoFontFamily
                horizontalAlignment: Text.AlignHCenter
                visible: mappingList.count === 0
            }
        }

        // ── 连接信息 ──
        Text {
            id: statusText
            Layout.fillWidth: true
            text: {
                if (root.connectionError) return "错误: " + root.connectionError
                if (root.connectionState === 1) return "已连接"
                if (root.connectionState === 2) return "连接失败"
                return "未测试"
            }
            visible: true
            color: {
                if (root.connectionError) return root.dangerColor
                if (root.connectionState === 1) return root.accentColor
                if (root.connectionState === 2) return root.dangerColor
                return root.mutedInkColor
            }
            font.pixelSize: 11
            font.family: root.monoFontFamily
            wrapMode: Text.WordWrap
        }
    }
}
