import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Rectangle {
    id: pipeFlow
    width: 200
    height: 30
    color: ThemeTokens.colorBgBase
    border.color: ThemeTokens.colorBorder
    border.width: ThemeTokens.borderThin
    radius: ThemeTokens.radiusSm

    // Pipe flow visualization
    Canvas {
        id: canvas
        anchors.fill: parent
        onPaint: {
            var ctx = getContext("2d");
            ctx.beginPath();
            ctx.moveTo(0, 15);
            ctx.quadraticCurveTo(100, 0, 200, 15);
            ctx.strokeStyle = ThemeTokens.pipeFlow;
            ctx.lineWidth = 4;
            ctx.stroke();
        }
    }

    // Flow animation
    PropertyAnimation {
        target: pipeFlow
        property: "x"
        from: 0
        to: 100
        duration: 3000
        loops: Animation.Infinite
        running: true
    }

    // Flow direction indicator
    Text {
        text: "→"
        color: ThemeTokens.pipeFlow
        font.pixelSize: 18
        anchors.centerIn: parent
    }

    // Flow rate indicator
    Text {
        text: flowRate.toFixed(2) + " m³/s"
        color: ThemeTokens.statusText
        font.pixelSize: 12
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 5
        anchors.horizontalCenter: parent.horizontalCenter
    }

    property real flowRate: 0.0
    property bool critical: false
}