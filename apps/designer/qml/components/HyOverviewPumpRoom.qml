import QtQuick
import QtQuick.Layouts
import Qt5Compat.GraphicalEffects

import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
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
        spacing: 8

        Text {
            text: "水泵房"
            color: tokens.pageTextPrimary
            font.pixelSize: 17
            font.bold: true
            font.family: headingFontFamily
        }

        RowLayout {
            spacing: 12
            PumpUnit { title: "水泵1"; status: "运行"; pressure: "0.42 MPa"; current: "12.4 A"; statusColor: tokens.pageSuccess }
            PumpUnit { title: "水泵2"; status: "停止"; pressure: "0.00 MPa"; current: "0.0 A"; statusColor: tokens.colorDanger }
        }
    }

    component PumpUnit: Rectangle {
        id: pump
        property string title: "水泵"
        property string status: "运行"
        property string pressure: "0.00 MPa"
        property string current: "0.0 A"
        property color statusColor: tokens.pageSuccess
        property string monoFontFamily: "Cascadia Mono"
        width: 220
        height: 98
        radius: 10
        gradient: Gradient {
            GradientStop { position: 0.0; color: tokens.pageSurfaceRaised }
            GradientStop { position: 1.0; color: tokens.pageSurfaceDeep }
        }
        border.width: 1
        border.color: tokens.pageSurfacePanel

        RowLayout {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 10

            Image {
                Layout.preferredWidth: 64
                Layout.preferredHeight: 64
                source: "qrc:/assets/primitives/devices/fluid/device-pump-generic.svg"
                fillMode: Image.PreserveAspectFit
                smooth: true
            }

            ColumnLayout {
                spacing: 4
                Text {
                    text: pump.title
                    color: tokens.pageTextPrimary
                    font.pixelSize: 13
                    font.bold: true
                }
                Text {
                    text: pump.pressure
                    color: tokens.pageAccentLight
                    font.pixelSize: 12
                    font.family: monoFontFamily
                }
                Text {
                    text: pump.current
                    color: tokens.pageAccentLight
                    font.pixelSize: 12
                    font.family: monoFontFamily
                }
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                Layout.preferredWidth: 48
                Layout.preferredHeight: 22
                radius: 11
                color: pump.statusColor
                Text {
                    anchors.centerIn: parent
                    text: pump.status
                    color: tokens.pageSurfaceDeep
                    font.pixelSize: 10
                    font.bold: true
                }
            }
        }
    }
}
