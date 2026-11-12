import QtQuick
import Qt5Compat.GraphicalEffects

import "../../../common/qml/theme" as SharedTokens
Item {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: conv
    property string title: "皮带机"
    property string statusText: "运行"
    property color statusColor: tokens.pageSuccess
    property string speed: "0.00 m/s"
    property string current: "0.0 A"
    property bool selected: false
    property real rotation: 0
    property bool running: statusText === "运行"
    property string headingFontFamily: "Segoe UI"
    property string bodyFontFamily: "Segoe UI"
    property string monoFontFamily: "Cascadia Mono"

    width: 620
    height: 92

    // 流程箭头相位动画（原主壳 flowPhase 下沉到本组件）。
    // 容器必须是 Item（QtObject 无默认属性，无法承载动画子对象——加载期报
    // "Cannot assign to non-existent default property"）；0×0 不可见，仅作相位源。
    Item {
        id: flowPhase
        width: 0
        height: 0
        visible: false
        property real phase: 0
        // 显式动画（非值源）：`property real phase: 0` 已是对本属性的**绑定**，而 QML 规定
        // **值源与绑定不可并存**（qmllint `duplicate-property-binding`）⇒ 原 `NumberAnimation
        // on phase` 会静默禁用其中之一。改显式动画后初值绑定与动画同时成立（D121-b=A）。
        NumberAnimation {
            target: flowPhase; property: "phase"
            from: 0
            to: Math.PI * 2
            duration: 2000
            loops: Animation.Infinite
            running: true
        }
    }

    transform: Rotation {
        origin.x: conv.width / 2
        origin.y: conv.height / 2
        angle: conv.rotation
    }

    Rectangle {
        anchors.fill: parent
        radius: 10
        gradient: Gradient {
            GradientStop { position: 0.0; color: tokens.pageSurfaceRaised }
            GradientStop { position: 1.0; color: tokens.pageSurfaceRaised }
        }
        border.width: 1
        border.color: conv.selected ? tokens.pageAccentPrimary : tokens.pageSurfacePanel
        layer.enabled: true
        layer.effect: DropShadow {
            horizontalOffset: 0; verticalOffset: 3; radius: 10; samples: 13
            color: "#000000"; opacity: conv.selected ? 0.6 : 0.35
        }
        layer.samples: 2
    }

    // Belt frame drawn with crisp SVG for realistic look
    Image {
        x: 86
        y: 28
        width: parent.width - 180
        height: (sourceSize.height / sourceSize.width) * width
        source: "qrc:/assets/primitives/devices/material/device-belt-conveyor.svg"
        fillMode: Image.PreserveAspectFit
        smooth: true
        opacity: conv.running ? 1.0 : 0.75
    }

    // Animated coal particles and flow arrows on belt
    Row {
        x: 120
        y: 48
        width: conv.width - 260
        height: 20
        spacing: 36
        visible: conv.running
        Repeater {
            model: 10
            delegate: Text {
                text: index % 3 === 0 ? "●" : "▶"
                color: index % 3 === 0 ? tokens.shadowColorBase : tokens.pageAccentPrimary
                font.pixelSize: index % 3 === 0 ? 7 : 10
                opacity: 0.5 + 0.5 * Math.abs(Math.sin((index / 10) * Math.PI * 2 + flowPhase.phase))
            }
        }
    }

    // Motor box
    Rectangle {
        x: 10
        y: 24
        width: 70
        height: 44
        radius: 6
        gradient: Gradient {
            GradientStop { position: 0.0; color: tokens.pageSurfaceRaised }
            GradientStop { position: 1.0; color: tokens.pageSurfaceDeep }
        }
        border.width: 1
        border.color: conv.running ? tokens.pageSuccess : tokens.pageAccentPrimary
        // 运行中发光
        Rectangle {
            anchors.fill: parent
            anchors.margins: -3
            radius: parent.radius + 3
            color: "transparent"
            border.width: 1
            border.color: tokens.pageSuccess
            opacity: conv.running ? 0.4 : 0.15
            visible: true
        }
        Text {
            anchors.centerIn: parent
            text: "M"
            color: tokens.pageWarning
            font.pixelSize: 20
            font.bold: true
        }
    }

    Text {
        x: 14
        y: 6
        text: conv.title
        color: tokens.pageTextPrimary
        font.pixelSize: 13
        font.bold: true
        font.family: bodyFontFamily
    }

    Rectangle {
        x: 90
        y: 6
        width: 70
        height: 24
        radius: 12
        color: conv.statusColor
        opacity: 0.9
        Text {
            anchors.centerIn: parent
            text: conv.statusText
            color: tokens.pageSurfaceDeep
            font.pixelSize: 11
            font.bold: true
        }
    }

    Text {
        x: parent.width - 170
        y: 6
        text: "带速 " + conv.speed
        color: tokens.pageAccentLight
        font.pixelSize: 12
        font.family: monoFontFamily
    }

    Text {
        x: parent.width - 80
        y: 6
        text: "电流 " + conv.current
        color: tokens.pageAccentLight
        font.pixelSize: 12
        font.family: monoFontFamily
    }

    Rectangle {
        visible: conv.selected
        anchors.fill: parent
        anchors.margins: -6
        color: "transparent"
        border.width: 2
        border.color: tokens.pageAccentPrimary
        radius: 14
    }
}
