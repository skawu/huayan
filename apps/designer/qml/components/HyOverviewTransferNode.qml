import QtQuick
import Qt5Compat.GraphicalEffects

import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: tn
    property string title: "转载点"
    property string statusText: "运行"
    property color statusColor: tokens.pageSuccess
    property bool running: statusText === "运行"
    property string headingFontFamily: "Segoe UI"
    property string bodyFontFamily: "Segoe UI"
    property string monoFontFamily: "Cascadia Mono"
    width: 150
    height: 120
    radius: 12
    gradient: Gradient {
        GradientStop { position: 0.0; color: tokens.pageSurfaceRaised }
        GradientStop { position: 1.0; color: tokens.pageSurfaceRaised }
    }
    border.width: 1
    border.color: tokens.pageSurfacePanel
    layer.enabled: true
    layer.effect: DropShadow {
        horizontalOffset: 0; verticalOffset: 3; radius: 10; samples: 13
        color: "#000000"; opacity: 0.4
    }
    layer.samples: 2

    // 流程箭头相位动画（原主壳 flowPhase 下沉到本组件）
    // 容器必须是 Item（QtObject 无默认属性，无法承载动画子对象）；0×0 不可见，仅作相位源。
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

    // Hopper tower and coal pile drawn with canvas
    Canvas {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 24
        width: 110
        height: 88
        onPaint: {
            var ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)

            // Support legs
            ctx.strokeStyle = tokens.pageTextDim
            ctx.lineWidth = 2
            ctx.beginPath()
            ctx.moveTo(30, 40)
            ctx.lineTo(25, height)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(width - 30, 40)
            ctx.lineTo(width - 25, height)
            ctx.stroke()

            // Hopper funnel
            ctx.fillStyle = tokens.colorBorder
            ctx.strokeStyle = tokens.pageAccentPrimary
            ctx.lineWidth = 1.5
            ctx.beginPath()
            ctx.moveTo(20, 0)
            ctx.lineTo(width - 20, 0)
            ctx.lineTo(width - 35, 40)
            ctx.lineTo(35, 40)
            ctx.closePath()
            ctx.fill()
            ctx.stroke()

            // Coal pile at the base
            ctx.fillStyle = tokens.colorBgBase
            ctx.beginPath()
            ctx.moveTo(10, height)
            ctx.quadraticCurveTo(width / 2, height - 32, width - 10, height)
            ctx.closePath()
            ctx.fill()

            // Coal highlight
            ctx.fillStyle = tokens.shadowColorBase
            ctx.beginPath()
            ctx.moveTo(18, height)
            ctx.quadraticCurveTo(width / 2 + 5, height - 22, width - 18, height)
            ctx.closePath()
            ctx.fill()

            // Top rim of hopper
            ctx.fillStyle = tokens.pageSurfacePanelRaised
            ctx.beginPath()
            ctx.ellipse(width / 2, 0, width / 2 - 18, 6)
            ctx.fill()
        }
    }

    // Animated falling coal particles
    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 28
        width: 20
        height: 40
        spacing: 12
        visible: tn.running
        Repeater {
            model: 3
            delegate: Rectangle {
                width: 4; height: 4; radius: 2
                color: tokens.pageSurfaceWarnDeep
                opacity: 0.5 + 0.5 * Math.abs(Math.sin(flowPhase.phase + index * 2.1))
            }
        }
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 8
        text: tn.title
        color: tokens.pageTextPrimary
        font.pixelSize: 13
        font.bold: true
        font.family: bodyFontFamily
    }

    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 90
        width: 72
        height: 22
        radius: 11
        color: tn.statusColor
        Text {
            anchors.centerIn: parent
            text: tn.statusText
            color: tokens.pageSurfaceDeep
            font.pixelSize: 11
            font.bold: true
        }
    }
}
