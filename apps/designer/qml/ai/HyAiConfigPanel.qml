pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/// @brief AI 服务配置面板
///
/// 提供 AI 服务地址配置、模型选择、输入/输出 Tag 映射管理。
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
    property int labelWidth: 110

    color: panelColor
    radius: 8
    border.width: 1
    border.color: borderColor

    // ── UI state ──
    property string aiServiceUrl: "http://localhost:8083"
    property string selectedModel: "iris_classifier"
    property var availableModels: ["iris_classifier"]
    property var tagMappings: []  // list of {device, inputTags, outputTags, modelName}

    // Connection state: 0=unknown, 1=connected, 2=error
    property int connectionState: 0
    property string connectionError: ""

    function refreshModels() {
        // In a full implementation this would call GET /api/v1/models
        console.log("HyAiConfigPanel: refreshModels requested")
    }

    function testConnection() {
        // In a full implementation this would call GET /api/v1/health
        console.log("HyAiConfigPanel: testConnection to", aiServiceUrl)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 16

        // ── 标题 ──
        Text {
            text: "AI 推理服务配置"
            color: inkColor
            font.pixelSize: 15
            font.bold: true
            font.family: root.headingFontFamily
        }

        // ── AI 服务地址 ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "服务地址"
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
                placeholderText: "http://localhost:8083"
                text: root.aiServiceUrl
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
                    root.aiServiceUrl = text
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

        // ── 模型选择 ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "推理模型"
                color: mutedInkColor
                font.pixelSize: 12
                font.family: root.monoFontFamily
                Layout.preferredWidth: root.labelWidth
                verticalAlignment: Text.AlignVCenter
            }

            ComboBox {
                id: modelSelector
                Layout.fillWidth: true
                implicitHeight: 32
                model: root.availableModels
                currentIndex: {
                    var idx = root.availableModels.indexOf(root.selectedModel)
                    return idx >= 0 ? idx : 0
                }
                onCurrentTextChanged: {
                    root.selectedModel = currentText
                }

                contentItem: Text {
                    text: modelSelector.currentText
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
                    border.color: modelSelector.activeFocus ? root.accentColor : root.borderColor
                }

                popup: Popup {
                    y: modelSelector.height
                    width: modelSelector.width
                    implicitHeight: contentItem.contentHeight
                    padding: 1

                    contentItem: ListView {
                        clip: true
                        implicitHeight: contentHeight
                        model: modelSelector.delegateModel
                        currentIndex: modelSelector.highlightedIndex
                    }

                    background: Rectangle {
                        color: tokens.pageSurfaceDeep
                        radius: 4
                        border.width: 1
                        border.color: root.borderColor
                    }
                }

                delegate: ItemDelegate {
                    width: modelSelector.width
                    implicitHeight: 28
                    contentItem: Text {
                        text: model
                        color: modelSelector.highlightedIndex === index ? root.accentColor : root.inkColor
                        font.pixelSize: 12
                        font.family: root.monoFontFamily
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 8
                    }
                    background: Rectangle {
                        color: modelSelector.highlightedIndex === index ? tokens.pageSurfaceRaised : "transparent"
                    }
                }
            }

            Button {
                id: refreshBtn
                text: "⟳"
                implicitHeight: 30
                implicitWidth: 32
                contentItem: Text {
                    text: refreshBtn.text
                    color: tokens.pageTextPrimary
                    font.pixelSize: 14
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    color: tokens.pageSurfacePanelRaised
                    radius: 4
                }
                onClicked: root.refreshModels()
            }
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
                    text: "Tag 映射"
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
                        // In a full implementation this opens a dialog
                        console.log("HyAiConfigPanel: add mapping")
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
            model: root.tagMappings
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
                            text: "设备: " + (modelData ? modelData.device : "")
                            color: inkColor
                            font.pixelSize: 11
                            font.family: root.monoFontFamily
                        }

                        Text {
                            text: "输入: " + (modelData ? modelData.inputTags.join(", ") : "")
                            color: mutedInkColor
                            font.pixelSize: 10
                            font.family: root.monoFontFamily
                            elide: Text.ElideRight
                        }

                        Text {
                            text: "输出: " + (modelData ? modelData.outputTags.join(", ") : "")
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
                            console.log("HyAiConfigPanel: delete mapping", index)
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
