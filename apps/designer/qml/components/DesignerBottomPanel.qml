pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../apps/common/qml/theme" as SharedTokens

Rectangle {
    id: root

    property bool bottomPanelVisible: true
    property string activeBottomPanel: "output"
    property string bottomPanelTitle: "输出"
    property string bottomPanelText: ""
    property var tokens: SharedTokens.HySharedDesignTokens {}
    property color panelColor: tokens.colorBgPanelAlt
    property color panelSoftColor: tokens.colorBgPanel
    property color borderColor: tokens.colorBorder
    property color inkColor: tokens.colorTextPrimary
    property color mutedInkColor: tokens.colorTextSecondary
    property color highlightColor: tokens.colorAccent
    property string bodyFontFamily: "Segoe UI"

    signal hideRequested()

    Layout.fillWidth: true
    Layout.preferredHeight: 156
    radius: 0
    color: Qt.darker(panelColor, 1.08)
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
                    model: [
                        { key: "problems", label: "问题", badge: "1" },
                        { key: "validation", label: "校验", badge: "1" },
                        { key: "logs", label: "日志", badge: "3" },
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
                    color: tokens.pageSurfaceDeep
                    border.width: 1
                    border.color: tokens.pageSurfaceRaised

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        anchors.rightMargin: 8
                        spacing: 6
                        Text { text: "✕ 错误 1"; color: tokens.pageDangerSoft; font.pixelSize: 11; font.family: root.bodyFontFamily }
                        Text { text: "△ 警告 1"; color: tokens.pageWarning; font.pixelSize: 11; font.family: root.bodyFontFamily }
                        Text { text: "ⓘ 信息 3"; color: tokens.pageAccentLight; font.pixelSize: 11; font.family: root.bodyFontFamily }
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
            color: tokens.pageSurfaceDeep
            border.width: tokens.borderThin
            border.color: tokens.pageSurfaceRaised

            TextArea {
                anchors.fill: parent
                anchors.margins: tokens.spaceSm
                readOnly: true
                wrapMode: TextArea.WrapAnywhere
                text: root.bottomPanelText.length > 0 ? root.bottomPanelText : "10:24:01.123  信息  运行  工程加载成功\n10:24:02.345  信息  仿真  仿真已启动\n10:24:05.678  警告  校验  点位 设备.电流 在 3#皮带机 中未绑定\n10:24:06.789  错误  绑定  绑定表达式错误：设备.带速 对象不存在\n10:24:10.234  信息  发布  发布配置检查完成，未发现问题"
                color: tokens.pageTextPrimary
                selectByMouse: true
                font.pixelSize: tokens.fontSm
                font.family: "Cascadia Mono"
                background: null
            }
        }
    }
}