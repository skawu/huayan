import QtQuick
import QtQuick.Layouts
import Qt5Compat.GraphicalEffects

Rectangle {
    property string bodyFontFamily: "Segoe UI"
    radius: 14
    gradient: Gradient {
        GradientStop { position: 0.0; color: "#182a3a" }
        GradientStop { position: 1.0; color: "#0f1e2c" }
    }
    border.width: 1
    border.color: "#2b5676"
    layer.enabled: true
    layer.effect: DropShadow {
        horizontalOffset: 0; verticalOffset: 3; radius: 12; samples: 13
        color: "#000000"; opacity: 0.4
    }
    layer.samples: 2

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 8

        Text {
            text: "系统控制"
            color: "#e6f0fb"
            font.pixelSize: 15
            font.bold: true
        }

        RowLayout {
            spacing: 10
            ControlButton { label: "启动系统"; fillColor: "#24d18b" }
            ControlButton { label: "停止系统"; fillColor: "#ef5350" }
            ControlButton { label: "故障复位"; fillColor: "#4eb2ff" }
            ControlButton { label: "消音"; fillColor: "#6b7886" }
        }
    }

    component ControlButton: Rectangle {
        id: cb
        property string label: "按钮"
        property color fillColor: "#4eb2ff"
        property bool pressed: false
        property string bodyFontFamily: "Segoe UI"
        width: 104
        height: 34
        radius: 6
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.lighter(cb.fillColor, 1.15) }
            GradientStop { position: 1.0; color: cb.fillColor }
        }
        border.width: 1
        border.color: Qt.lighter(cb.fillColor, 1.3)
        // 微弱阴影
        layer.enabled: true
        layer.effect: DropShadow {
            horizontalOffset: 0; verticalOffset: 2; radius: 4; samples: 9
            color: "#000000"; opacity: 0.3
        }
        layer.samples: 2
        Text {
            anchors.centerIn: parent
            text: cb.label
            color: "#061018"
            font.pixelSize: 12
            font.bold: true
            font.family: bodyFontFamily
        }
    }
}
