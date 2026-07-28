import QtQuick
import QtQuick.Layouts

Rectangle {
    id: cam
    property string text: "摄像头"
    property string bodyFontFamily: "Segoe UI"
    width: 110
    height: 34
    radius: 17
    gradient: Gradient {
        GradientStop { position: 0.0; color: "#153048" }
        GradientStop { position: 1.0; color: "#0a1a28" }
    }
    border.width: 1
    border.color: "#4eb2ff"

    Image {
        x: 8
        anchors.verticalCenter: parent.verticalCenter
        width: 18
        height: 18
        source: "qrc:/assets/primitives/devices/material/device-camera-node.svg"
        fillMode: Image.PreserveAspectFit
        smooth: true
    }

    Text {
        x: 32
        anchors.verticalCenter: parent.verticalCenter
        text: cam.text
        color: "#dbe8f2"
        font.pixelSize: 12
        font.family: bodyFontFamily
    }
}
