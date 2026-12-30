pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Item {
    id: root

    required property string pageId
    required property string pageTitle
    required property string workspaceTitle
    property string pageState: "blocked"
    property string description: "该页面路由已建立，业务能力将在后续 Atomic Task 中实现。"

    readonly property var stateCatalog: [
        { key: "loading", label: "加载中", color: HyTokens.stateSimulated },
        { key: "empty", label: "空状态", color: HyTokens.stateOffline },
        { key: "error", label: "错误", color: HyTokens.stateCritical },
        { key: "read-only", label: "只读", color: HyTokens.stateUncertain },
        { key: "disabled", label: "禁用", color: HyTokens.textDisabled },
        { key: "blocked", label: "待后继任务", color: HyTokens.stateWarning }
    ]

    Rectangle {
        anchors.fill: parent
        color: HyTokens.surfaceCanvas

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: HyTokens.spaceXl
            spacing: HyTokens.spaceLg

            RowLayout {
                Layout.fillWidth: true
                spacing: HyTokens.spaceMd

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: HyTokens.spaceXs

                    Text {
                        text: root.pageId + " · " + root.pageTitle
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: HyTokens.fontSizeWorkspaceTitle
                        font.weight: HyTokens.fontWeightTitle
                    }

                    Text {
                        text: root.workspaceTitle + "工作区 / 静态页面容器"
                        color: HyTokens.textSecondary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: HyTokens.fontSizeBody
                    }
                }

                Rectangle {
                    implicitWidth: statusLabel.implicitWidth + HyTokens.spaceLg
                    implicitHeight: HyTokens.controlHeightSm
                    radius: HyTokens.radiusMd
                    color: HyTokens.brandSoft
                    border.color: HyTokens.borderSubtle
                    border.width: HyTokens.borderWidthDefault

                    Text {
                        id: statusLabel
                        anchors.centerIn: parent
                        text: root.pageState
                        color: HyTokens.brandPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: HyTokens.fontSizeCaption
                        font.weight: HyTokens.fontWeightControl
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: HyTokens.borderSubtle
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: HyTokens.radiusLg
                color: HyTokens.surfacePanel
                border.color: HyTokens.borderSubtle
                border.width: HyTokens.borderWidthDefault

                ColumnLayout {
                    anchors.centerIn: parent
                    width: Math.min(parent.width - HyTokens.spaceXl * 2, 640)
                    spacing: HyTokens.spaceMd

                    Rectangle {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.preferredWidth: 56
                        Layout.preferredHeight: 56
                        radius: HyTokens.radiusLg
                        color: HyTokens.brandSoft
                        border.color: HyTokens.brandPrimary
                        border.width: HyTokens.borderWidthDefault

                        Text {
                            anchors.centerIn: parent
                            text: root.pageId
                            color: HyTokens.brandPrimary
                            font.family: HyTokens.fontCodeFamily
                            font.pixelSize: HyTokens.fontSizePanelTitle
                            font.weight: HyTokens.fontWeightTitle
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.pageTitle
                        horizontalAlignment: Text.AlignHCenter
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: HyTokens.fontSizePanelTitle
                        font.weight: HyTokens.fontWeightTitle
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.description
                        wrapMode: Text.WordWrap
                        horizontalAlignment: Text.AlignHCenter
                        color: HyTokens.textSecondary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: HyTokens.fontSizeBody
                    }

                    RowLayout {
                        Layout.alignment: Qt.AlignHCenter
                        spacing: HyTokens.spaceSm

                        Repeater {
                            model: root.stateCatalog

                            delegate: Rectangle {
                                required property var modelData
                                implicitWidth: stateText.implicitWidth + HyTokens.spaceMd
                                implicitHeight: HyTokens.controlHeightXs
                                radius: HyTokens.radiusSm
                                color: modelData.key === root.pageState ? HyTokens.selectionBackground : HyTokens.surfacePanelAlt
                                border.color: modelData.key === root.pageState ? modelData.color : HyTokens.borderSubtle
                                border.width: HyTokens.borderWidthDefault

                                RowLayout {
                                    anchors.centerIn: parent
                                    spacing: HyTokens.spaceXs

                                    Rectangle {
                                        Layout.preferredWidth: HyTokens.statusDotSize
                                        Layout.preferredHeight: HyTokens.statusDotSize
                                        radius: width / 2
                                        color: HyTokens.selectedForeground(modelData.key === root.pageState, modelData.color)
                                    }

                                    Text {
                                        id: stateText
                                        text: modelData.label
                                        color: HyTokens.selectedForeground(modelData.key === root.pageState, HyTokens.textSecondary)
                                        font.family: HyTokens.fontFamily
                                        font.pixelSize: HyTokens.fontSizeCaption
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
