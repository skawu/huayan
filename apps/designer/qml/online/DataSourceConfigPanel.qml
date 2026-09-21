pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.Online 1.0

/// @brief 在线模式数据源配置面板（CRUD）。
///
/// 显示已注册数据源列表，支持添加、编辑、删除、测试连接。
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
    property string headingFontFamily: "Segoe UI"
    property string monoFontFamily: "Consolas"

    color: panelColor
    radius: 8
    border.width: 1
    border.color: borderColor

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        // ── 标题 ──
        Text {
            text: "数据源配置"
            color: inkColor
            font.pixelSize: 15
            font.bold: true
            font.family: root.headingFontFamily
        }

        // ── 数据源列表 ──
        ListView {
            id: dsListView
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 6
            clip: true

            model: {
                var json = OnlineConfigManager.dataSourcesJson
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
                width: dsListView.width
                height: 56
                radius: 6
                color: tokens.pageSurfaceDeep
                border.width: 1
                border.color: root.borderColor

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 10

                    // 状态灯
                    Rectangle {
                        Layout.preferredWidth: 10
                        Layout.preferredHeight: 10
                        radius: 5
                        color: {
                            switch (modelData.status) {
                            case 1: return root.accentColor  // online
                            case 2: return root.dangerColor  // offline
                            case 3: return root.dangerColor  // error
                            default: return root.mutedInkColor  // unknown
                            }
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 6

                            Text {
                                text: modelData.name || ""
                                color: root.inkColor
                                font.pixelSize: 12
                                font.family: root.headingFontFamily
                                font.bold: true
                            }

                            Rectangle {
                                visible: modelData.type && modelData.type.length > 0
                                Layout.preferredHeight: 18
                                implicitWidth: labelMetrics.width + 10
                                radius: 3
                                color: tokens.pageSurfacePanelRaised

                                Text {
                                    id: labelMetrics
                                    text: modelData.type || ""
                                    color: root.accentColor
                                    font.pixelSize: 10
                                    font.family: root.monoFontFamily
                                    anchors.centerIn: parent
                                }
                            }
                        }

                        Text {
                            text: modelData.endpoint || ""
                            color: root.mutedInkColor
                            font.pixelSize: 10
                            font.family: root.monoFontFamily
                        }
                    }

                    // 操作按钮
                    Button {
                        text: "测试"
                        implicitHeight: 26
                        implicitWidth: 50
                        font.pixelSize: 10

                        contentItem: Text {
                            text: "测试"
                            color: tokens.pageTextPrimary
                            font.pixelSize: 10
                            font.family: root.headingFontFamily
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }

                        background: Rectangle {
                            color: tokens.pageSurfacePanelRaised
                            radius: 4
                        }

                        onClicked: {
                            OnlineConfigManager.testDataSourceConnection(modelData.id)
                        }
                    }

                    Button {
                        text: "删除"
                        implicitHeight: 26
                        implicitWidth: 50
                        font.pixelSize: 10

                        contentItem: Text {
                            text: "删除"
                            color: root.dangerColor
                            font.pixelSize: 10
                            font.family: root.headingFontFamily
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }

                        background: Rectangle {
                            color: tokens.colorBgBase
                            radius: 4
                        }

                        onClicked: {
                            OnlineConfigManager.removeDataSource(modelData.id)
                        }
                    }
                }
            }
        }

        // ── 分隔线 ──
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: root.borderColor
        }

        // ── 添加新数据源表单 ──
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "添加数据源"
                color: mutedInkColor
                font.pixelSize: 12
                font.family: root.headingFontFamily
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 8
                rowSpacing: 6

                Text { text: "名称"; color: mutedInkColor; font.pixelSize: 11; font.family: root.monoFontFamily }
                TextField {
                    id: newName
                    Layout.fillWidth: true
                    implicitHeight: 28
                    placeholderText: "例如: PLC-1"
                    color: inkColor
                    placeholderTextColor: mutedInkColor
                    font.pixelSize: 11
                    font.family: root.monoFontFamily
                    background: Rectangle { color: tokens.pageSurfaceDeep; radius: 4; border.width: 1; border.color: root.borderColor }
                }

                Text { text: "类型"; color: mutedInkColor; font.pixelSize: 11; font.family: root.monoFontFamily }
                ComboBox {
                    id: newType
                    Layout.fillWidth: true
                    implicitHeight: 28
                    model: ["mqtt", "opcua", "modbus", "plc"]
                    currentIndex: 0
                    font.pixelSize: 11
                    font.family: root.monoFontFamily
                    background: Rectangle { color: tokens.pageSurfaceDeep; radius: 4; border.width: 1; border.color: root.borderColor }
                }

                Text { text: "端点"; color: mutedInkColor; font.pixelSize: 11; font.family: root.monoFontFamily }
                TextField {
                    id: newEndpoint
                    Layout.fillWidth: true
                    implicitHeight: 28
                    placeholderText: "例如: tcp://localhost:1883/tags/"
                    color: inkColor
                    placeholderTextColor: mutedInkColor
                    font.pixelSize: 11
                    font.family: root.monoFontFamily
                    background: Rectangle { color: tokens.pageSurfaceDeep; radius: 4; border.width: 1; border.color: root.borderColor }
                }

                Text { text: "描述"; color: mutedInkColor; font.pixelSize: 11; font.family: root.monoFontFamily }
                TextField {
                    id: newDescription
                    Layout.fillWidth: true
                    implicitHeight: 28
                    placeholderText: "可选描述"
                    color: inkColor
                    placeholderTextColor: mutedInkColor
                    font.pixelSize: 11
                    font.family: root.monoFontFamily
                    background: Rectangle { color: tokens.pageSurfaceDeep; radius: 4; border.width: 1; border.color: root.borderColor }
                }
            }

            Button {
                id: addBtn
                text: "添加"
                Layout.alignment: Qt.AlignRight
                implicitHeight: 30
                implicitWidth: 100

                contentItem: Text {
                    text: addBtn.text
                    color: tokens.pageTextPrimary
                    font.pixelSize: 12
                    font.family: root.headingFontFamily
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                background: Rectangle {
                    color: root.accentColor
                    radius: 4
                }

                onClicked: {
                    if (newName.text.length === 0 || newEndpoint.text.length === 0) return
                    OnlineConfigManager.addDataSource("", newName.text, newType.currentText, newEndpoint.text, newDescription.text)
                    newName.text = ""
                    newEndpoint.text = ""
                    newDescription.text = ""
                    newType.currentIndex = 0
                }
            }
        }
    }
}
