import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../theme" as Theme
Window {
    property var tokens: Theme.HyDesignTokens {}
    id: errorPage
    title: "Huayan Runtime - Error"
    width: 640
    height: 480
    visible: true
    color: tokens.colorBgBase

    Rectangle {
        anchors.fill: parent
        color: tokens.colorBgBase

        ColumnLayout {
            anchors.centerIn: parent
            spacing: 20
            width: parent.width * 0.8

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "⚠️"
                font.pixelSize: 48
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "Runtime Startup Error"
                font.pixelSize: 24
                font.bold: true
                color: tokens.pageDangerSoft
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: tokens.pageSurfaceViolet
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                Layout.fillWidth: true
                text: "The application failed to initialize the main interface.\n\n" +
                      "Possible causes:\n" +
                      "• Missing or corrupted QML resource files\n" +
                      "• Incompatible Qt runtime libraries\n" +
                      "• Insufficient system resources\n\n" +
                      "Please check the startup log for details:\n" +
                      "%TEMP%/huayan-runtime-startup.log"
                font.pixelSize: 14
                color: tokens.pageAccentSoft
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                lineHeight: 1.5
            }

            Button {
                Layout.alignment: Qt.AlignHCenter
                text: "Exit Application"
                onClicked: Qt.quit()
                background: Rectangle {
                    color: parent.pressed ? tokens.pageDanger : tokens.pageDangerSoft
                    radius: 4
                }
                contentItem: Text {
                    text: parent.text
                    color: "white"
                    font.pixelSize: 14
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }
}
