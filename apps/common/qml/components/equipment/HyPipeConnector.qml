pragma ComponentBehavior: Bound

import QtQuick

/*!
    \qmltype HyPipeConnector
    \inqmlmodule Huayan.Shared.Components.Equipment

    \brief Connects two device anchor points with a curved pipe and animated flow.

    Renders a thick quadratic-bezier pipe line between (x1,y1) and (x2,y2) with
    a slight perpendicular curve. Color is driven by \c medium and overlaid by
    \c currentState. White flow dots travel along the curve when \c isFlowing
    is true.
*/
Item {
    id: root

    /* ----- public properties ----- */

    /// Start anchor point X
    property real x1: 0
    /// Start anchor point Y
    property real y1: 0
    /// End anchor point X
    property real x2: 100
    /// End anchor point Y
    property real y2: 0

    /// Medium type — drives pipe colour: "water", "air", "oil", "material"
    property string medium: "water"
    /// Flow direction: 1 = forward (x1→x2), -1 = reverse (x2→x1)
    property int flowDirection: 1
    /// Animate flow dots when true
    property bool isFlowing: false
    /// Operating state: 0=normal, 1=offline, 2=alarm, 3=warning
    property int currentState: 0

    /* ----- internal ----- */

    readonly property color __mediumColor: {
        switch (root.medium) {
        case "air":      return "#00BCD4"
        case "oil":      return "#FFC107"
        case "material": return "#795548"
        default:         return "#2196F3"  // water
        }
    }

    readonly property color __pipeColor: {
        if (root.currentState === 1) return "#9E9E9E"  // offline
        if (root.currentState === 2) return "#F44336"  // alarm
        if (root.currentState === 3) return "#FF9800"  // warning
        return root.__mediumColor                       // normal
    }

    // -- geometry computed once per layout --
    readonly property real __dx:  x2 - x1
    readonly property real __dy:  y2 - y1
    readonly property real __len: Math.sqrt(__dx * __dx + __dy * __dy)

    readonly property real __mx:  (x1 + x2) / 2
    readonly property real __my:  (y1 + y2) / 2

    // unit perpendicular (safe division)
    readonly property real __px: -__dy / Math.max(root.__len, 1)
    readonly property real __py:  __dx / Math.max(root.__len, 1)

    // quadratic bezier control point (15 % offset perpendicular)
    readonly property real __cpx: root.__mx + root.__px * root.__len * 0.15
    readonly property real __cpy: root.__my + root.__py * root.__len * 0.15

    // bounding box of the three control points
    readonly property real __minX: Math.min(x1, x2, root.__cpx)
    readonly property real __maxX: Math.max(x1, x2, root.__cpx)
    readonly property real __minY: Math.min(y1, y2, root.__cpy)
    readonly property real __maxY: Math.max(y1, y2, root.__cpy)

    readonly property real __pad: 14

    // position & size to enclose the whole curve
    x:      root.__minX - root.__pad
    y:      root.__minY - root.__pad
    width:  root.__maxX - root.__minX + root.__pad * 2
    height: root.__maxY - root.__minY + root.__pad * 2

    // -- flow animation (0→1 → 0→1 …) --
    property real __flowPos: 0

    SequentialAnimation {
        running: root.isFlowing && root.__len > 2
        loops:   Animation.Infinite

        NumberAnimation {
            target: root; property: "__flowPos"
            from:      0
            to:        1
            duration:  2000
            easing.type: Easing.Linear
        }
    }

    // -- pipe renderer --
    Canvas {
        id: canvas
        anchors.fill: parent
        antialiasing: true

        onPaint: {
            var ctx = canvas.getContext("2d");

            // local coordinates (relative to root's top-left)
            var sX = root.x1 - root.x;
            var sY = root.y1 - root.y;
            var eX = root.x2 - root.x;
            var eY = root.y2 - root.y;
            var cX = root.__cpx - root.x;
            var cY = root.__cpy - root.y;

            ctx.clearRect(0, 0, canvas.width, canvas.height);
            ctx.lineCap = "round";

            if (root.__len < 2) return;            // degenerate → skip

            // ---- pipe shadow / outline ----
            ctx.beginPath();
            ctx.moveTo(sX, sY);
            ctx.quadraticCurveTo(cX, cY, eX, eY);
            ctx.lineWidth   = 11;
            ctx.strokeStyle = Qt.darker(root.__pipeColor, 1.35);
            ctx.stroke();

            // ---- pipe body ----
            ctx.beginPath();
            ctx.moveTo(sX, sY);
            ctx.quadraticCurveTo(cX, cY, eX, eY);
            ctx.lineWidth   = 8;
            ctx.strokeStyle = root.__pipeColor;
            ctx.stroke();

            // ---- state highlight (glow stripe) ----
            if (root.currentState >= 2) {
                ctx.beginPath();
                ctx.moveTo(sX, sY);
                ctx.quadraticCurveTo(cX, cY, eX, eY);
                ctx.lineWidth   = 3;
                ctx.strokeStyle = Qt.rgba(1, 1, 1, 0.35);
                ctx.stroke();
            }

            // ---- flow dots ----
            if (root.isFlowing) {
                var numDots = 6;
                for (var i = 0; i < numDots; i++) {
                    var t;
                    if (root.flowDirection === -1)
                        t = (1.0 - root.__flowPos + i / numDots) % 1.0;
                    else
                        t = (root.__flowPos + i / numDots) % 1.0;

                    var pt = bezierPoint(t, sX, sY, cX, cY, eX, eY);

                    ctx.beginPath();
                    ctx.arc(pt.x, pt.y, 3.5, 0, Math.PI * 2);
                    ctx.fillStyle = "white";
                    ctx.fill();
                }
            }
        }

        // helper: quadratic bezier evaluation
        function bezierPoint(t, x0, y0, x1, y1, x2, y2) {
            var u  = 1 - t;
            var uu = u * u;
            var tt = t * t;
            return {
                x: uu * x0 + 2 * u * t * x1 + tt * x2,
                y: uu * y0 + 2 * u * t * y1 + tt * y2
            };
        }

        Connections {
            target: root

            function on__flowPosChanged()     { canvas.requestPaint(); }
            function onX1Changed()            { canvas.requestPaint(); }
            function onY1Changed()            { canvas.requestPaint(); }
            function onX2Changed()            { canvas.requestPaint(); }
            function onY2Changed()            { canvas.requestPaint(); }
            function onMediumChanged()        { canvas.requestPaint(); }
            function onCurrentStateChanged()  { canvas.requestPaint(); }
            function onIsFlowingChanged()     { canvas.requestPaint(); }
            function onFlowDirectionChanged() { canvas.requestPaint(); }
        }
    }
}
