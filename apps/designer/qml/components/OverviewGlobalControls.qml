import QtQuick
import QtQuick.Layouts
import Qt5Compat.GraphicalEffects

import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    property string bodyFontFamily: "Segoe UI"
    radius: 14
    gradient: Gradient {
        GradientStop { position: 0.0; color: tokens.pageSurfaceRaised }
        GradientStop { position: 1.0; color: tokens.pageSurfaceRaised }
    }
    border.width: 1
    border.color: tokens.pageSurfacePanel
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
            color: tokens.pageTextPrimary
            font.pixelSize: 15
            font.bold: true
        }

        RowLayout {
            spacing: 10
            ControlButton { label: "启动系统"; fillColor: tokens.pageSuccess }
            ControlButton { label: "停止系统"; fillColor: tokens.colorDanger }
            ControlButton { label: "故障复位"; fillColor: tokens.pageAccentPrimary }
            ControlButton { label: "消音"; fillColor: tokens.pageTextDim }
        }
    }

    component ControlButton: Rectangle {
        id: cb
        property string label: "按钮"
        property color fillColor: tokens.pageAccentPrimary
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
            color: tokens.pageSurfaceDeep
            font.pixelSize: 12
            font.bold: true
            font.family: bodyFontFamily
        }
    }
}
