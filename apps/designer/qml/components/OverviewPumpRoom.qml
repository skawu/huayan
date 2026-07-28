import QtQuick
import QtQuick.Layouts
import Qt5Compat.GraphicalEffects

Rectangle {
    property string headingFontFamily: "Segoe UI"
    property string bodyFontFamily: "Segoe UI"
    property string monoFontFamily: "Cascadia Mono"
    radius: 12
    gradient: Gradient {
        GradientStop { position: 0.0; color: "#182a3a" }
        GradientStop { position: 1.0; color: "#0f1e2c" }
    }
    border.width: 1
    border.color: "#2b5676"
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
            color: "#e6f0fb"
            font.pixelSize: 17
            font.bold: true
            font.family: headingFontFamily
        }

        RowLayout {
            spacing: 12
            PumpUnit { title: "水泵1"; status: "运行"; pressure: "0.42 MPa"; current: "12.4 A"; statusColor: "#24d18b" }
            PumpUnit { title: "水泵2"; status: "停止"; pressure: "0.00 MPa"; current: "0.0 A"; statusColor: "#ef5350" }
        }
    }

    component PumpUnit: Rectangle {
        id: pump
        property string title: "水泵"
        property string status: "运行"
        property string pressure: "0.00 MPa"
        property string current: "0.0 A"
        property color statusColor: "#24d18b"
        property string monoFontFamily: "Cascadia Mono"
        width: 220
        height: 98
        radius: 10
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#152536" }
            GradientStop { position: 1.0; color: "#0a151e" }
        }
        border.width: 1
        border.color: "#345f80"

        RowLayout {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 10

            Image {
                width: 64
                height: 64
                source: "qrc:/assets/primitives/devices/fluid/device-pump-generic.svg"
                fillMode: Image.PreserveAspectFit
                smooth: true
            }

            ColumnLayout {
                spacing: 4
                Text {
                    text: pump.title
                    color: "#e6f0fb"
                    font.pixelSize: 13
                    font.bold: true
                }
                Text {
                    text: pump.pressure
                    color: "#9fd3ff"
                    font.pixelSize: 12
                    font.family: monoFontFamily
                }
                Text {
                    text: pump.current
                    color: "#9fd3ff"
                    font.pixelSize: 12
                    font.family: monoFontFamily
                }
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                width: 48
                height: 22
                radius: 11
                color: pump.statusColor
                Text {
                    anchors.centerIn: parent
                    text: pump.status
                    color: "#061018"
                    font.pixelSize: 10
                    font.bold: true
                }
            }
        }
    }
}
