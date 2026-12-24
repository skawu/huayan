pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0
import "../../../common/qml/theme" as SharedTokens

Rectangle {
    id: root

    property bool bottomPanelVisible: true
    property string activeBottomPanel: "output"
    property string bottomPanelTitle: "输出"
    property string bottomPanelText: ""
    // 真实运行计数（由宿主按校验/日志结果写入），默认 0 = 无数据，不伪造。
    property int problemCount: 0
    property int validationCount: 0
    property int logCount: 0
    property var tokens: SharedTokens.HySharedDesignTokens
    property color panelColor: HyTokens.surfacePanel
    property color panelSoftColor: HyTokens.surfacePanelAlt
    property color borderColor: HyTokens.borderSubtle
    property color inkColor: HyTokens.textPrimary
    property color mutedInkColor: HyTokens.textSecondary
    property color highlightColor: HyTokens.brandPrimary
    property string bodyFontFamily: "Segoe UI"

    signal hideRequested()

    Layout.fillWidth: true
    Layout.preferredHeight: root.bottomPanelVisible ? 156 : 0
    visible: root.bottomPanelVisible
    radius: 0
    color: root.panelColor
    border.width: tokens.borderThin
    border.color: borderColor

    function tabTitleFor(key) {
        if (key === "problems") return "问题"
        if (key === "validation") return "校验"
        if (key === "logs") return "日志"
        if (key === "simulation") return "仿真结果"
        return "输出"
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 0
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 36
            color: root.panelColor
            border.width: tokens.borderThin
            border.color: root.borderColor

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                spacing: 4

                Repeater {
                    // 计数来自真实运行态；无数据时不显示徽标，不用固定数字冒充校验结果。
                    model: [
                        { key: "problems", label: "问题", badge: root.problemCount > 0 ? String(root.problemCount) : "" },
                        { key: "validation", label: "校验", badge: root.validationCount > 0 ? String(root.validationCount) : "" },
                        { key: "logs", label: "日志", badge: root.logCount > 0 ? String(root.logCount) : "" },
                        { key: "output", label: "输出", badge: "" },
                        { key: "simulation", label: "仿真结果", badge: "" }
                    ]

                    delegate: Rectangle {
                        required property var modelData
                        implicitWidth: modelData.key === "simulation" ? 96 : 76
                        implicitHeight: 32
                        radius: 0
                        color: root.activeBottomPanel === modelData.key ? root.panelSoftColor : "transparent"
                        border.width: root.activeBottomPanel === modelData.key ? tokens.borderThin : 0
                        border.color: root.activeBottomPanel === modelData.key ? root.highlightColor : root.borderColor

                        RowLayout {
                            anchors.centerIn: parent
                            spacing: 5

                            Text {
                                text: modelData.label
                                color: root.activeBottomPanel === modelData.key ? root.inkColor : root.mutedInkColor
                                font.pixelSize: tokens.fontSm
                                font.bold: root.activeBottomPanel === modelData.key
                                font.family: root.bodyFontFamily
                            }

                            Rectangle {
                                visible: modelData.badge.length > 0
                                implicitWidth: 18
                                implicitHeight: 16
                                radius: 8
                                color: modelData.key === "problems" ? tokens.pageSurfaceAlarmDeep : modelData.key === "validation" ? tokens.pageSurfaceWarnDeep : tokens.pageSurfacePanelRaised
                                border.width: 1
                                border.color: modelData.key === "problems" ? tokens.colorDanger : modelData.key === "validation" ? tokens.pageWarning : root.highlightColor

                                Text {
                                    anchors.centerIn: parent
                                    text: modelData.badge
                                    color: modelData.key === "problems" ? tokens.pageDangerSoft : modelData.key === "validation" ? tokens.pageWarning : root.inkColor
                                    font.pixelSize: 10
                                    font.family: root.bodyFontFamily
                                    font.bold: true
                                }
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                root.activeBottomPanel = modelData.key
                                root.bottomPanelTitle = root.tabTitleFor(modelData.key)
                            }
                        }
                    }
                }

                Item { Layout.fillWidth: true }

                Rectangle {
                    implicitWidth: 210
                    implicitHeight: 26
                    radius: 4
                    color: root.panelSoftColor
                    border.width: 1
                    border.color: root.borderColor

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        anchors.rightMargin: 8
                        spacing: 6
                        // 无真实校验结果时明确写「暂无问题」，不显示伪造计数。
                        Text {
                            text: (root.problemCount + root.validationCount + root.logCount) === 0
                                  ? "暂无问题" : ("问题 " + root.problemCount + " · 校验 " + root.validationCount)
                            color: root.mutedInkColor
                            font.pixelSize: 11
                            font.family: root.bodyFontFamily
                        }
                    }
                }

                Button {
                    id: clearButton
                    text: "清空"
                    implicitWidth: 58
                    implicitHeight: 26

                    contentItem: Text {
                        text: clearButton.text
                        color: root.inkColor
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        font.pixelSize: root.tokens.fontXs
                        font.family: root.bodyFontFamily
                        font.bold: true
                    }

                    background: Rectangle {
                        radius: 4
                        color: root.panelSoftColor
                        border.width: root.tokens.borderThin
                        border.color: root.borderColor
                    }
                }

                Button {
                    id: hideButton
                    text: "隐藏"
                    implicitWidth: 58
                    implicitHeight: 26
                    onClicked: root.hideRequested()

                    contentItem: Text {
                        text: hideButton.text
                        color: root.inkColor
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        font.pixelSize: root.tokens.fontXs
                        font.family: root.bodyFontFamily
                        font.bold: true
                    }

                    background: Rectangle {
                        radius: 4
                        color: root.panelSoftColor
                        border.width: root.tokens.borderThin
                        border.color: root.borderColor
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 0
            color: root.panelColor
            border.width: tokens.borderThin
            border.color: root.borderColor

            TextArea {
                anchors.fill: parent
                anchors.margins: tokens.spaceSm
                readOnly: true
                wrapMode: TextArea.WrapAnywhere
                // 无真实日志时显示诚实的空状态，绝不伪造运行/仿真/发布记录。
                text: root.bottomPanelText.length > 0 ? root.bottomPanelText : "暂无日志输出。工程操作与校验结果会在此显示。"
                color: root.inkColor
                selectByMouse: true
                font.pixelSize: tokens.fontSm
                font.family: "Cascadia Mono"
                background: null
            }
        }
    }
}