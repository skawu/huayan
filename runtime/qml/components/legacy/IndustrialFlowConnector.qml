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
    readonly property real markerCount: Math.max(1, Math.floor(root.length / 52))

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
        x: root.fromPoint.x - root.x + 8
        y: root.fromPoint.y - root.y - root.thickness / 2 + 10
        width: Math.max(root.length - 18, 1)
        height: root.thickness + 4
        radius: root.thickness / 2
        color: "#0c1d2a"
        border.width: 1
        border.color: "#17384d"
        rotation: root.angle
        transformOrigin: Item.Left
        opacity: 0.5
    }

    Rectangle {
        x: root.fromPoint.x - root.x + 18
        y: root.fromPoint.y - root.y - root.thickness / 2 + 18
        width: Math.max(root.length - 40, 1)
        height: root.thickness + 10
        radius: root.thickness / 2
        color: "#091723"
        border.width: 1
        border.color: "#1a405b"
        rotation: root.angle
        transformOrigin: Item.Left
        opacity: 0.42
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
        x: root.fromPoint.x - root.x - 26
        y: root.fromPoint.y - root.y - 26
        width: 18
        height: 52
        radius: 7
        color: "#0d2231"
        border.width: 1
        border.color: Qt.darker(root.lineColor, 1.1)
        rotation: root.angle
        transformOrigin: Item.Center
        opacity: 0.78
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
        model: root.markerCount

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

    Repeater {
        model: Math.max(1, root.markerCount - 1)

        Rectangle {
            required property int index
            x: root.fromPoint.x - root.x + 22 + index * 52
            y: root.fromPoint.y - root.y - root.thickness / 2 - 16
            width: 6
            height: 14
            radius: 3
            color: "#11283b"
            border.width: 1
            border.color: Qt.darker(root.lineColor, 1.15)
            rotation: root.angle
            transformOrigin: Item.Left
            opacity: 0.82
        }
    }

    Repeater {
        model: root.markerCount

        Rectangle {
            required property int index
            x: root.fromPoint.x - root.x + 18 + index * 52
            y: root.fromPoint.y - root.y - root.thickness / 2 - 8
            width: 10
            height: 6
            radius: 2
            color: "#17354a"
            border.width: 1
            border.color: Qt.darker(root.lineColor, 1.2)
            rotation: root.angle
            transformOrigin: Item.Left
            opacity: 0.78
        }
    }

    Rectangle {
        x: root.toPoint.x - root.x - 18
        y: root.toPoint.y - root.y - 20
        width: 14
        height: 40
        radius: 6
        color: "#102031"
        border.width: 1
        border.color: root.lineColor
        rotation: root.angle
        transformOrigin: Item.Center
        opacity: 0.88
    }

    Rectangle {
        x: root.toPoint.x - root.x - 52
        y: root.toPoint.y - root.y - 44
        width: 34
        height: 88
        radius: 10
        color: "#0a1824"
        border.width: 1
        border.color: "#234e6d"
        rotation: root.angle
        transformOrigin: Item.Center
        opacity: 0.76
    }

    Rectangle {
        x: root.toPoint.x - root.x - 40
        y: root.toPoint.y - root.y - 34
        width: 24
        height: 68
        radius: 8
        color: "#0d2130"
        border.width: 1
        border.color: Qt.darker(root.lineColor, 1.1)
        rotation: root.angle
        transformOrigin: Item.Center
        opacity: 0.8
    }

    Repeater {
        model: 3

        Rectangle {
            required property int index
            x: root.toPoint.x - root.x - 32 - index * 12
            y: root.toPoint.y - root.y - 24 + index * 4
            width: 12
            height: 48 - index * 6
            radius: 4
            color: "#102638"
            border.width: 1
            border.color: Qt.darker(root.lineColor, 1.2)
            rotation: root.angle
            transformOrigin: Item.Center
            opacity: 0.78
        }
    }

    Rectangle {
        x: root.toPoint.x - root.x - 62
        y: root.toPoint.y - root.y - 14
        width: 40
        height: 12
        radius: 6
        color: "#17384d"
        border.width: 1
        border.color: root.lineColor
        rotation: root.angle
        transformOrigin: Item.Center
        opacity: 0.84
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
