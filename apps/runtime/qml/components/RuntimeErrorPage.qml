pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../theme" as Theme
Rectangle {
    property var tokens: Theme.HyDesignTokens {}
    id: root

    property color panelColor: tokens.pageSurfaceDeep
    property color panelAltColor: tokens.colorBgBase
    property color accentColor: tokens.pageDangerSoft
    property color borderColor: tokens.pageSurfacePanelRaised
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextMuted
    property color highlightColor: tokens.pageAccentCyan
    property string headingFontFamily: "Bahnschrift"
    property string bodyFontFamily: "Segoe UI"

    property string errorTitle: "运行时错误"
    property string errorPath: ""
    property string errorReason: "未知错误"
    property string errorDetails: ""
    property string errorLogPath: ""

    signal backRequested()
    signal exitRequested()

    function copyErrorDetails() {
        var text = "Error: " + root.errorTitle + "\n" +
                   "Path: " + root.errorPath + "\n" +
                   "Reason: " + root.errorReason + "\n" +
                   "Details: " + root.errorDetails + "\n" +
                   "Log: " + root.errorLogPath
        Qt.clipboard.text = text
    }

    color: panelColor

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 48
        spacing: 24

        Item { Layout.fillHeight: true }

        ColumnLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 16
            Layout.preferredWidth: 480

            Rectangle {
                implicitWidth: 64
                implicitHeight: 64
                radius: 16
                color: accentColor
                opacity: 0.2

                Text {
                    anchors.centerIn: parent
                    text: "!"
                    color: accentColor
                    font.pixelSize: 32
                    font.bold: true
                    font.family: headingFontFamily
                }
            }

            Text {
                text: root.errorTitle
                color: accentColor
                font.pixelSize: 24
                font.bold: true
                font.family: headingFontFamily
                Layout.alignment: Qt.AlignHCenter
            }

            Rectangle {
                Layout.fillWidth: true
                radius: 12
                color: panelAltColor
                border.width: 1
                border.color: borderColor

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 10

                    RowLayout {
                        spacing: 8

                        Text {
                            text: "路径："
                            color: mutedInkColor
                            font.pixelSize: 12
                            font.family: bodyFontFamily
                            font.bold: true
                        }

                        Text {
                            text: root.errorPath
                            color: inkColor
                            font.pixelSize: 12
                            font.family: bodyFontFamily
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                        }
                    }

                    RowLayout {
                        spacing: 8

                        Text {
                            text: "原因："
                            color: mutedInkColor
                            font.pixelSize: 12
                            font.family: bodyFontFamily
                            font.bold: true
                        }

                        Text {
                            text: root.errorReason
                            color: accentColor
                            font.pixelSize: 12
                            font.family: bodyFontFamily
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                        }
                    }

                    ColumnLayout {
                        spacing: 4

                        Text {
                            text: "技术详情："
                            color: mutedInkColor
                            font.pixelSize: 12
                            font.family: bodyFontFamily
                            font.bold: true
                        }

                        Text {
                            text: root.errorDetails.length > 0 ? root.errorDetails : "无详细信息"
                            color: inkColor
                            font.pixelSize: 11
                            font.family: bodyFontFamily
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            textFormat: Text.RichText
                        }
                    }

                    RowLayout {
                        spacing: 8

                        Text {
                            text: "日志位置："
                            color: mutedInkColor
                            font.pixelSize: 12
                            font.family: bodyFontFamily
                            font.bold: true
                        }

                        Text {
                            text: root.errorLogPath.length > 0 ? root.errorLogPath : "(日志未记录)"
                            color: highlightColor
                            font.pixelSize: 11
                            font.family: bodyFontFamily
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                        }
                    }
                }
            }

            RowLayout {
                spacing: 12

                Rectangle {
                    implicitWidth: 140
                    implicitHeight: 44
                    radius: 10
                    color: panelAltColor
                    border.width: 1
                    border.color: borderColor

                    Text {
                        anchors.centerIn: parent
                        text: "返回欢迎页"
                        color: inkColor
                        font.pixelSize: 13
                        font.family: bodyFontFamily
                        font.bold: true
                    }

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        onEntered: parent.border.color = highlightColor
                        onExited: parent.border.color = borderColor
                        onClicked: root.backRequested()
                    }
                }

                Rectangle {
                    implicitWidth: 140
                    implicitHeight: 44
                    radius: 10
                    color: panelAltColor
                    border.width: 1
                    border.color: borderColor

                    Text {
                        anchors.centerIn: parent
                        text: "退出应用"
                        color: accentColor
                        font.pixelSize: 13
                        font.family: bodyFontFamily
                        font.bold: true
                    }

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        onEntered: parent.border.color = accentColor
                        onExited: parent.border.color = borderColor
                        onClicked: root.exitRequested()
                    }
                }

                Rectangle {
                    implicitWidth: 140
                    implicitHeight: 44
                    radius: 10
                    color: panelAltColor
                    border.width: 1
                    border.color: borderColor

                    Text {
                        anchors.centerIn: parent
                        text: "复制详情"
                        color: highlightColor
                        font.pixelSize: 13
                        font.family: bodyFontFamily
                        font.bold: true
                    }

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        onEntered: parent.border.color = highlightColor
                        onExited: parent.border.color = borderColor
                        onClicked: root.copyErrorDetails()
                    }
                }
            }
        }

        Item { Layout.fillHeight: true }
    }
}