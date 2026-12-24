pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    required property color pageColor
    required property color themeSoftLine
    required property real designWidth
    required property real designHeight
    required property real stageScale
    required property bool showingValidationLayout
    required property Component validationTemplate
    required property var themeObject

    readonly property real stageWidth: root.designWidth * root.stageScale
    readonly property real stageHeight: root.designHeight * root.stageScale
    readonly property real safeStageWidth: Math.max(stageWidth, 1)
    readonly property real safeStageHeight: Math.max(stageHeight, 1)
    readonly property real baseGridStep: Math.max(Math.min(64 * root.stageScale, 180), 28)
    readonly property real fineGridStep: Math.max(baseGridStep / 2, 14)

    property alias stageHost: stageHost

    Rectangle {
        anchors.fill: parent
        color: root.pageColor
    }

    Canvas {
        anchors.fill: parent
        visible: root.showingValidationLayout
        opacity: 0.38
        onPaint: {
            const ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)

            ctx.strokeStyle = root.themeSoftLine
            ctx.lineWidth = 1
            ctx.setLineDash([1, 3])
            for (let x = 0.5; x <= root.stageWidth; x += root.fineGridStep) {
                ctx.beginPath()
                ctx.moveTo(x, 0)
                ctx.lineTo(x, root.stageHeight)
                ctx.stroke()
            }
            for (let y = 0.5; y <= root.stageHeight; y += root.fineGridStep) {
                ctx.beginPath()
                ctx.moveTo(0, y)
                ctx.lineTo(root.stageWidth, y)
                ctx.stroke()
            }

            ctx.strokeStyle = Qt.lighter(root.themeSoftLine, 1.35)
            ctx.lineWidth = 1.1
            ctx.setLineDash([])
            for (let mx = 0.5; mx <= root.stageWidth; mx += root.baseGridStep) {
                ctx.beginPath()
                ctx.moveTo(mx, 0)
                ctx.lineTo(mx, root.stageHeight)
                ctx.stroke()
            }
            for (let my = 0.5; my <= root.stageHeight; my += root.baseGridStep) {
                ctx.beginPath()
                ctx.moveTo(0, my)
                ctx.lineTo(root.stageWidth, my)
                ctx.stroke()
            }
        }
    }

    Item {
        id: stageHost
        // Keep the scene in design coordinates and scale the whole stage.
        // Scaling the item size alone left design-space children (e.g. a pump
        // at x=1242) outside the clipped 1366-wide viewport.
        width: root.designWidth
        height: root.designHeight
        clip: true
        transform: Scale {
            origin.x: 0
            origin.y: 0
            xScale: root.stageScale
            yScale: root.stageScale
        }
    }

    Loader {
        anchors.fill: stageHost
        active: root.showingValidationLayout
        sourceComponent: root.validationTemplate
        onLoaded: {
            const themeProperty = "theme"
            if (item && root.themeObject && (themeProperty in item)) {
                item[themeProperty] = root.themeObject
            }
        }
    }
}
