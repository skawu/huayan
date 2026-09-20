import QtQuick
import QtQuick.Layouts
import Qt5Compat.GraphicalEffects

import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: silo
    property real fillLevel: 0.72
    property string headingFontFamily: "Segoe UI"
    property string bodyFontFamily: "Segoe UI"
    property string monoFontFamily: "Cascadia Mono"
    radius: 12
    gradient: Gradient {
        GradientStop { position: 0.0; color: tokens.pageSurfaceRaised }
        GradientStop { position: 1.0; color: tokens.pageSurfaceRaised }
    }
    border.width: 1
    border.color: tokens.pageSurfacePanel
    layer.enabled: true
    layer.effect: DropShadow {
        horizontalOffset: 0; verticalOffset: 4; radius: 16; samples: 17
        color: "#000000"; opacity: 0.45
    }
    layer.samples: 2

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 10

        Text {
            text: "煤仓料位"
            color: tokens.pageTextPrimary
            font.pixelSize: 17
            font.bold: true
            font.family: headingFontFamily
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            Image {
                anchors.centerIn: parent
                width: 160
                height: 160
                source: "qrc:/assets/primitives/devices/material/device-coal-bunker.svg"
                fillMode: Image.PreserveAspectFit
                smooth: true
            }

            // Fill level bar on the right side of silo
            Rectangle {
                x: parent.width / 2 + 72
                y: 20
                width: 8
                height: 120
                radius: 4
                color: tokens.pageSurfaceRaised
                border.width: 1
                border.color: tokens.pageSurfacePanel

                Rectangle {
                    anchors.bottom: parent.bottom
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.margins: 2
                    height: (parent.height - 4) * silo.fillLevel
                    radius: 3
                    color: silo.fillLevel > 0.8 ? tokens.colorDanger : (silo.fillLevel > 0.5 ? tokens.pageWarning : tokens.pageSuccess)
                }
            }

            // Level value badge
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 86
                width: 96
                height: 30
                radius: 6
                color: tokens.pageSurfaceRaised
                border.width: 1
                border.color: tokens.pageSurfacePanel
                Text {
                    anchors.centerIn: parent
                    text: "3.25 m"
                    color: tokens.pageAccentLight
                    font.pixelSize: 14
                    font.bold: true
                    font.family: monoFontFamily
                }
            }
        }

        Text {
            text: "料位 " + (silo.fillLevel * 100).toFixed(0) + "%"
            color: tokens.pageAccentLight
            font.pixelSize: 16
            font.bold: true
            font.family: monoFontFamily
            Layout.alignment: Qt.AlignHCenter
        }
    }
}
