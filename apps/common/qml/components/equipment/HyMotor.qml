pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    property real current: 0.0
    property real temperature: 0.0
    property real vibration: 0.0
    property real rpm: 0.0
    property real power: 0.0
    property bool isRunning: false
    property bool hasAlarm: false
    property real ratedCurrent: 100.0
    property int currentState: 0  // 0=normal, 1=offline, 2=alarm, 3=warning

    implicitWidth: 100
    implicitHeight: 80

    // ── State colors ──
    readonly property var __stateColors: [
        "#00FF7F",   // 0 normal
        "#808080",   // 1 offline
        "#FF0000",   // 2 alarm
        "#FFA500"    // 3 warning
    ]

    // ── Shaft rotation animation ──
    property real __shaftAngle: 0

    NumberAnimation {
        target: root; property: "__shaftAngle"
        from: 0
        to: 360
        // Higher rpm → faster rotation (shorter duration per full spin)
        duration: Math.max(80, 120000 / Math.max(1, root.rpm))
        loops: Animation.Infinite
        running: root.isRunning
    }

    on__shaftAngleChanged: motorCanvas.requestPaint()
    onCurrentStateChanged: motorCanvas.requestPaint()
    onHasAlarmChanged: motorCanvas.requestPaint()

    // ── SVG-style motor graphic via Canvas ──
    Canvas {
        id: motorCanvas
        anchors.fill: parent

        onPaint: {
            var ctx = getContext("2d");
            var w = width;
            var h = height;
            var ci = Math.min(Math.max(root.currentState, 0), 3);
            var stateColor = root.__stateColors[ci];

            ctx.clearRect(0, 0, w, h);

            // ── Background fill ──
            ctx.fillStyle = "#F8F9FA";
            ctx.fillRect(0, 0, w, h);

            // ── State-colored border ──
            ctx.strokeStyle = stateColor;
            ctx.lineWidth = 2;
            ctx.strokeRect(1, 1, w - 2, h - 2);

            // ── Motor body dimensions ──
            var mbX = 12, mbY = 18, mbW = 46, mbH = 38;
            var radius = 6;

            // Motor body gradient (cylindrical look)
            var grad = ctx.createLinearGradient(mbX, mbY, mbX, mbY + mbH);
            grad.addColorStop(0, "#EBECED");
            grad.addColorStop(0.35, "#D5D7DA");
            grad.addColorStop(0.65, "#C4C6CA");
            grad.addColorStop(1, "#ABADB2");
            ctx.fillStyle = grad;

            // Rounded rectangle body
            ctx.beginPath();
            ctx.moveTo(mbX + radius, mbY);
            ctx.lineTo(mbX + mbW - radius, mbY);
            ctx.quadraticCurveTo(mbX + mbW, mbY, mbX + mbW, mbY + radius);
            ctx.lineTo(mbX + mbW, mbY + mbH - radius);
            ctx.quadraticCurveTo(mbX + mbW, mbY + mbH, mbX + mbW - radius, mbY + mbH);
            ctx.lineTo(mbX + radius, mbY + mbH);
            ctx.quadraticCurveTo(mbX, mbY + mbH, mbX, mbY + mbH - radius);
            ctx.lineTo(mbX, mbY + radius);
            ctx.quadraticCurveTo(mbX, mbY, mbX + radius, mbY);
            ctx.closePath();
            ctx.fill();
            ctx.strokeStyle = "#94979C";
            ctx.lineWidth = 1;
            ctx.stroke();

            // ── Cooling fins (horizontal ridges) ──
            ctx.save();
            ctx.strokeStyle = "#A0A3A8";
            ctx.lineWidth = 0.8;
            var finCount = 5;
            var finGap = mbH / (finCount + 1);
            for (var f = 1; f <= finCount; f++) {
                var fy = mbY + f * finGap;
                ctx.beginPath();
                ctx.moveTo(mbX + 5, fy);
                ctx.lineTo(mbX + mbW - 5, fy);
                ctx.stroke();
            }
            ctx.restore();

            // ── Front end-plate ring ──
            ctx.save();
            ctx.strokeStyle = "#8A8D92";
            ctx.lineWidth = 1.2;
            ctx.beginPath();
            ctx.moveTo(mbX + mbW - 7, mbY + 4);
            ctx.lineTo(mbX + mbW - 7, mbY + mbH - 4);
            ctx.stroke();
            ctx.restore();

            // ── Shaft (with rotation animation) ──
            var sX = mbX + mbW;
            var sY = mbY + mbH / 2;
            var sLen = w - sX - 5;
            var sHalfH = 2.5;

            ctx.save();
            ctx.translate(sX, sY);
            ctx.rotate(root.__shaftAngle * Math.PI / 180);

            // Shaft body
            ctx.fillStyle = "#9A9CA0";
            ctx.strokeStyle = "#707276";
            ctx.lineWidth = 0.5;
            ctx.fillRect(0, -sHalfH, sLen, sHalfH * 2);
            ctx.strokeRect(0, -sHalfH, sLen, sHalfH * 2);

            // Rotation indicator (colored key-way stripe)
            ctx.fillStyle = "#E65100";
            ctx.fillRect(1, -sHalfH - 0.5, 5, 1.5);

            // Second indicator on opposite side for visual clarity
            ctx.fillRect(sLen * 0.4, sHalfH - 1, 5, 1.5);

            ctx.restore();

            // ── State color subtle overlay ──
            ctx.fillStyle = stateColor;
            ctx.globalAlpha = 0.07;
            ctx.fillRect(2, 2, w - 4, h - 4);
            ctx.globalAlpha = 1.0;

            // ── Alarm indicator dot ──
            if (root.hasAlarm) {
                ctx.fillStyle = "#FF0000";
                ctx.beginPath();
                ctx.arc(w - 9, 9, 3.5, 0, Math.PI * 2);
                ctx.fill();
                ctx.strokeStyle = "#FFFFFF";
                ctx.lineWidth = 1;
                ctx.stroke();
            }
        }
    }

    // ── Data overlays ──

    Text {
        id: rpmText
        anchors.left: parent.left
        anchors.leftMargin: 4
        anchors.top: parent.top
        anchors.topMargin: 3
        text: root.rpm.toFixed(0) + " RPM"
        font.pixelSize: 8
        font.bold: true
        color: root.currentState === 1 ? "#9E9E9E" : "#333333"
        visible: root.isRunning && root.rpm > 0
    }

    Text {
        id: currentText
        anchors.right: parent.right
        anchors.rightMargin: 4
        anchors.top: parent.top
        anchors.topMargin: 2
        text: root.current.toFixed(1) + "A"
        font.pixelSize: 9
        color: root.currentState === 2 ? "#FF0000" : "#616161"
    }

    Text {
        id: tempText
        anchors.right: parent.right
        anchors.rightMargin: 4
        anchors.top: currentText.bottom
        anchors.topMargin: 1
        text: root.temperature.toFixed(0) + "°C"
        font.pixelSize: 9
        color: root.temperature > 80 ? "#FF0000" : "#616161"
    }

    Text {
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 2
        anchors.horizontalCenter: parent.horizontalCenter
        text: "电机"
        font.pixelSize: 11
        font.bold: true
        color: root.currentState === 1 ? "#9E9E9E" : "#333333"
    }
}
