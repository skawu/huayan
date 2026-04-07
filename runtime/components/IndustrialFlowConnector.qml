pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    property point fromPoint: Qt.point(0, 0)
    property point toPoint: Qt.point(100, 0)
    property url arrowSource: "qrc:/runtime/assets/icons/flow-arrow.svg"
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
        color: "#0a1520"
        border.width: 1
        border.color: Qt.darker(root.lineColor, 1.4)
        rotation: root.angle
        transformOrigin: Item.Left
        opacity: 0.92
    }

    Rectangle {
        x: root.fromPoint.x - root.x - root.thickness
        y: root.fromPoint.y - root.y - root.thickness
        width: root.thickness * 2
        height: root.thickness * 2
        radius: root.thickness
        color: "#08121c"
        border.width: 1
        border.color: root.lineColor
        opacity: 0.86
    }

    Rectangle {
        x: root.fromPoint.x - root.x
        y: root.fromPoint.y - root.y - root.thickness / 2 + 1
        width: Math.max(root.length, 1)
        height: Math.max(root.thickness - 2, 2)
        radius: root.thickness / 2
        color: root.lineColor
        opacity: 0.8
        rotation: root.angle
        transformOrigin: Item.Left
    }

    Repeater {
        model: Math.max(1, Math.floor(root.length / 52))

        Rectangle {
            required property int index
            x: root.fromPoint.x - root.x + 16 + index * 52
            y: root.fromPoint.y - root.y - 1
            width: 12
            height: 2
            color: "#7ccfff"
            opacity: 0.28
            rotation: root.angle
            transformOrigin: Item.Left
        }
    }

    Rectangle {
        x: root.toPoint.x - root.x - root.thickness
        y: root.toPoint.y - root.y - root.thickness
        width: root.thickness * 2
        height: root.thickness * 2
        radius: root.thickness
        color: "#08121c"
        border.width: 1
        border.color: root.lineColor
        opacity: 0.86
    }

    Image {
        x: root.toPoint.x - root.x - 24
        y: root.toPoint.y - root.y - 12
        width: 24
        height: 24
        source: root.arrowSource
        fillMode: Image.PreserveAspectFit
        rotation: root.angle
        transformOrigin: Item.Center
        smooth: true
        opacity: 0.95
    }
}
