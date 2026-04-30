pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property color panelColor: "#07111a"
    property color panelAltColor: "#0d1d2b"
    property color accentColor: "#ff6f6f"
    property color borderColor: "#214767"
    property color inkColor: "#dbe8f2"
    property color mutedInkColor: "#7e97ac"
    property string headingFontFamily: "Bahnschrift"
    property string bodyFontFamily: "Segoe UI"

    property string errorTitle: "运行时错误"
    property string errorPath: ""
    property string errorReason: "未知错误"
    property string errorDetails: ""

    signal backRequested()

    color: panelColor

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 48
        spacing: 24

        Item { Layout.fillHeight: true }

        ColumnLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 16
            Layout.preferredWidth: 400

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
                padding: 16
                spacing: 12

                ColumnLayout {
                    anchors.fill: parent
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
                            text: "详情："
                            color: mutedInkColor
                            font.pixelSize: 12
                            font.family: bodyFontFamily
                            font.bold: true
                        }

                        Text {
                            text: root.errorDetails
                            color: inkColor
                            font.pixelSize: 11
                            font.family: bodyFontFamily
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            textFormat: Text.RichText
                        }
                    }
                }
            }

            Rectangle {
                implicitWidth: 160
                implicitHeight: 44
                radius: 10
                color: accentColor

                Text {
                    anchors.centerIn: parent
                    text: "返回"
                    color: "#08111b"
                    font.pixelSize: 14
                    font.family: bodyFontFamily
                    font.bold: true
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: root.backRequested()
                }
            }
        }

        Item { Layout.fillHeight: true }
    }
}