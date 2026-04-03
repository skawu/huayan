pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    property point fromPoint: Qt.point(0, 0)
    property point toPoint: Qt.point(100, 0)
    property color lineColor: "#2dc6ff"
    property real thickness: 6

    x: Math.min(fromPoint.x, toPoint.x)
    y: Math.min(fromPoint.y, toPoint.y)
    width: Math.abs(toPoint.x - fromPoint.x)
    height: Math.abs(toPoint.y - fromPoint.y)

    readonly property real dx: toPoint.x - fromPoint.x
    readonly property real dy: toPoint.y - fromPoint.y
    readonly property real length: Math.sqrt(dx * dx + dy * dy)
    readonly property real angle: Math.atan2(dy, dx) * 180 / Math.PI

    Rectangle {
        x: root.fromPoint.x - root.x
        y: root.fromPoint.y - root.y - root.thickness / 2
        width: Math.max(root.length, 1)
        height: root.thickness
        radius: root.thickness / 2
        color: root.lineColor
        rotation: root.angle
        transformOrigin: Item.Left
        opacity: 0.8
    }

    Canvas {
        x: root.toPoint.x - root.x - 18
        y: root.toPoint.y - root.y - 12
        width: 24
        height: 24

        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.translate(width / 2, height / 2)
            ctx.rotate(root.angle * Math.PI / 180)
            ctx.fillStyle = root.lineColor
            ctx.beginPath()
            ctx.moveTo(8, 0)
            ctx.lineTo(-6, -7)
            ctx.lineTo(-6, 7)
            ctx.closePath()
            ctx.fill()
        }
    }
}
