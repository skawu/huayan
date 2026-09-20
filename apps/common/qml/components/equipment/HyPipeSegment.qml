pragma ComponentBehavior: Bound

import QtQuick

/*!
    \qmltype HyPipeSegment
    \inqmlmodule Huayan.Shared.Components.Equipment

    \brief A single pipe segment — straight (horizontal / vertical) or 90° elbow.

    Straight segments render as a thick line spanning the \c length dimension.
    Elbow segments render as a quarter-circle arc between two adjacent edges of a
    \c length × \c length square.  Medium and state drive the colour; white flow
    dots animate along the pipe when \c isFlowing is true.
*/
Item {
    id: root

    /* ----- public properties ----- */

    /// Pipe length (for elbow this is the length of each leg)
    property real length: 100

    /// Shape: "straight" or "elbow"
    property string shape: "straight"
    /// Straight orientation: "horizontal" or "vertical"  (ignored when shape !== "straight")
    property string orientation: "horizontal"

    /// Elbow bend: "right-down", "right-up", "left-down", "left-up"
    property string bendDirection: "right-down"

    /// Medium type — drives pipe colour: "water", "air", "oil", "material"
    property string medium: "water"
    /// Flow direction: 1 = forward (normal direction), -1 = reverse
    property int flowDirection: 1
    /// Animate flow dots when true
    property bool isFlowing: false
    /// Operating state: 0=normal, 1=offline, 2=alarm, 3=warning
    property int currentState: 0

    /* ----- internal ----- */

    readonly property real __pad: 14

    readonly property color __mediumColor: {
        switch (root.medium) {
        case "air":      return "#00BCD4"
        case "oil":      return "#FFC107"
        case "material": return "#795548"
        default:         return "#2196F3"  // water
        }
    }

    readonly property color __pipeColor: {
        if (root.currentState === 1) return "#9E9E9E"
        if (root.currentState === 2) return "#F44336"
        if (root.currentState === 3) return "#FF9800"
        return root.__mediumColor
    }

    // implicit size provides a sensible default; parent can override
    implicitWidth:  root.shape === "elbow"
        ? root.length + root.__pad * 2
        : (root.orientation === "horizontal"
            ? root.length + root.__pad * 2
            : 28 + root.__pad)

    implicitHeight: root.shape === "elbow"
        ? root.length + root.__pad * 2
        : (root.orientation === "vertical"
            ? root.length + root.__pad * 2
            : 28 + root.__pad)

    // -- flow animation --
    property real __flowPos: 0

    SequentialAnimation {
        running: root.isFlowing
        loops:   Animation.Infinite

        NumberAnimation {
            target: root; property: "__flowPos"
            from:      0
            to:        1
            duration:  2000
            easing.type: Easing.Linear
        }
    }

    // -- renderer --
    Canvas {
        id: canvas
        anchors.fill: parent
        antialiasing: true

        onPaint: {
            var ctx = canvas.getContext("2d");
            ctx.clearRect(0, 0, canvas.width, canvas.height);
            ctx.lineCap = "round";

            var w = canvas.width;
            var h = canvas.height;

            if (root.shape === "elbow") {
                paintElbow(ctx, w, h);
            } else {
                paintStraight(ctx, w, h);
            }
        }

        function paintStraight(ctx, w, h) {
            var midX = w / 2;
            var midY = h / 2;

            // ---- outline ----
            ctx.beginPath();
            if (root.orientation === "horizontal") {
                ctx.moveTo(0, midY);
                ctx.lineTo(w, midY);
            } else {
                ctx.moveTo(midX, 0);
                ctx.lineTo(midX, h);
            }
            ctx.lineWidth   = 12;
            ctx.strokeStyle = Qt.darker(root.__pipeColor, 1.35);
            ctx.stroke();

            // ---- body ----
            ctx.beginPath();
            if (root.orientation === "horizontal") {
                ctx.moveTo(0, midY);
                ctx.lineTo(w, midY);
            } else {
                ctx.moveTo(midX, 0);
                ctx.lineTo(midX, h);
            }
            ctx.lineWidth   = 8;
            ctx.strokeStyle = root.__pipeColor;
            ctx.stroke();

            // ---- state highlight ----
            if (root.currentState >= 2) {
                ctx.beginPath();
                if (root.orientation === "horizontal") {
                    ctx.moveTo(0, midY);
                    ctx.lineTo(w, midY);
                } else {
                    ctx.moveTo(midX, 0);
                    ctx.lineTo(midX, h);
                }
                ctx.lineWidth   = 3;
                ctx.strokeStyle = Qt.rgba(1, 1, 1, 0.35);
                ctx.stroke();
            }

            // ---- flow dots ----
            if (root.isFlowing) {
                var numDots = 5;
                for (var i = 0; i < numDots; i++) {
                    var t;
                    if (root.flowDirection === -1)
                        t = (1.0 - root.__flowPos + i / numDots) % 1.0;
                    else
                        t = (root.__flowPos + i / numDots) % 1.0;

                    if (root.orientation === "horizontal") {
                        var dotX = t * w;
                        ctx.beginPath();
                        ctx.arc(dotX, midY, 3.5, 0, Math.PI * 2);
                    } else {
                        var dotY = t * h;
                        ctx.beginPath();
                        ctx.arc(midX, dotY, 3.5, 0, Math.PI * 2);
                    }
                    ctx.fillStyle = "white";
                    ctx.fill();
                }
            }
        }

        function paintElbow(ctx, w, h) {
            // the arc lives in a square whose side is root.length
            // padded by root.__pad on each side
            var cx, cy, startAngle, endAngle;
            var r = Math.max(root.length / 2, 4);

            switch (root.bendDirection) {
            case "right-down":
                // entry: left-edge midpoint → exit: bottom-edge midpoint
                cx = root.__pad;
                cy = h - root.__pad;
                startAngle = -Math.PI / 2;   // twelve o'clock
                endAngle   = 0;               // three o'clock
                break;
            case "right-up":
                // entry: left-edge midpoint → exit: top-edge midpoint
                cx = root.__pad;
                cy = root.__pad;
                startAngle = Math.PI / 2;    // six o'clock
                endAngle   = 0;
                break;
            case "left-down":
                // entry: right-edge midpoint → exit: bottom-edge midpoint
                cx = w - root.__pad;
                cy = h - root.__pad;
                startAngle = Math.PI;         // nine o'clock
                endAngle   = Math.PI * 1.5;   // twelve o'clock
                break;
            case "left-up":
                // entry: right-edge midpoint → exit: top-edge midpoint
                cx = w - root.__pad;
                cy = root.__pad;
                startAngle = Math.PI * 1.5;  // twelve o'clock
                endAngle   = Math.PI * 2;    // nine o'clock (positive direction)
                break;
            }

            if (root.flowDirection === -1) {
                // swap angles for reverse flow
                var tmp = startAngle;
                startAngle = endAngle;
                endAngle = tmp;
            }

            // ---- outline ----
            ctx.beginPath();
            ctx.arc(cx, cy, r, startAngle, endAngle);
            ctx.lineWidth   = 12;
            ctx.strokeStyle = Qt.darker(root.__pipeColor, 1.35);
            ctx.stroke();

            // ---- body ----
            ctx.beginPath();
            ctx.arc(cx, cy, r, startAngle, endAngle);
            ctx.lineWidth   = 8;
            ctx.strokeStyle = root.__pipeColor;
            ctx.stroke();

            // ---- state highlight ----
            if (root.currentState >= 2) {
                ctx.beginPath();
                ctx.arc(cx, cy, r, startAngle, endAngle);
                ctx.lineWidth   = 3;
                ctx.strokeStyle = Qt.rgba(1, 1, 1, 0.35);
                ctx.stroke();
            }

            // ---- flow dots ----
            if (root.isFlowing) {
                var numDots = 5;
                var sweep = endAngle - startAngle;
                for (var i = 0; i < numDots; i++) {
                    var t;
                    if (root.flowDirection === -1)
                        t = (1.0 - root.__flowPos + i / numDots) % 1.0;
                    else
                        t = (root.__flowPos + i / numDots) % 1.0;

                    var angle = startAngle + sweep * t;
                    var dx = Math.cos(angle) * r;
                    var dy = Math.sin(angle) * r;

                    ctx.beginPath();
                    ctx.arc(cx + dx, cy + dy, 3.5, 0, Math.PI * 2);
                    ctx.fillStyle = "white";
                    ctx.fill();
                }
            }
        }

        Connections {
            target: root

            function on__flowPosChanged()      { canvas.requestPaint(); }
            function onLengthChanged()         { canvas.requestPaint(); }
            function onShapeChanged()          { canvas.requestPaint(); }
            function onOrientationChanged()    { canvas.requestPaint(); }
            function onBendDirectionChanged()  { canvas.requestPaint(); }
            function onMediumChanged()         { canvas.requestPaint(); }
            function onCurrentStateChanged()   { canvas.requestPaint(); }
            function onIsFlowingChanged()      { canvas.requestPaint(); }
            function onFlowDirectionChanged()  { canvas.requestPaint(); }
        }
    }
}
