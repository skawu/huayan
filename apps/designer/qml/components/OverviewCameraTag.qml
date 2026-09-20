import QtQuick
import QtQuick.Layouts

import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: cam
    property string text: "摄像头"
    property string bodyFontFamily: "Segoe UI"
    width: 110
    height: 34
    radius: 17
    gradient: Gradient {
        GradientStop { position: 0.0; color: tokens.colorBorderSoft }
        GradientStop { position: 1.0; color: tokens.pageSurfaceDeep }
    }
    border.width: 1
    border.color: tokens.pageAccentPrimary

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
        color: tokens.pageTextPrimary
        font.pixelSize: 12
        font.family: bodyFontFamily
    }
}
