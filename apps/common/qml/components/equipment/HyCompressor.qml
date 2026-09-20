pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    property real pressure: 0.0
    property real flowRate: 0.0
    property bool isRunning: false
    property int currentState: 0
    property bool hasAlarm: false
    property real temperature: 0.0
    property int speed: 0

    implicitWidth: 140
    implicitHeight: 120

    Rectangle {
        id: container
        anchors.fill: parent
        radius: 8
        color: currentState === 2 ? "#FFEBEE"
             : currentState === 3 ? "#FFF8E1"
             : "#F5F5F5"
        border.width: 2
        border.color: currentState === 0 ? "#00FF7F"
                     : currentState === 2 ? "#FF0000"
                     : currentState === 3 ? "#FFA500"
                     : "#808080"

        // === SVG-style compressor body drawn with Canvas ===
        Canvas {
            id: bodyCanvas
            anchors.fill: parent
            anchors.bottomMargin: 18

            onPaint: {
                var ctx = getContext("2d");
                if (!ctx) return;
                ctx.reset();

                // --- Cylinder body ---
                var cx = 18, cy = 30, cw = 72, ch = 38, cr = 8;
                ctx.fillStyle = "#B0BEC5";
                ctx.strokeStyle = "#78909C";
                ctx.lineWidth = 1.5;

                ctx.beginPath();
                ctx.moveTo(cx + cr, cy);
                ctx.lineTo(cx + cw - cr, cy);
                ctx.quadraticCurveTo(cx + cw, cy, cx + cw, cy + cr);
                ctx.lineTo(cx + cw, cy + ch - cr);
                ctx.quadraticCurveTo(cx + cw, cy + ch, cx + cw - cr, cy + ch);
                ctx.lineTo(cx + cr, cy + ch);
                ctx.quadraticCurveTo(cx, cy + ch, cx, cy + ch - cr);
                ctx.lineTo(cx, cy + cr);
                ctx.quadraticCurveTo(cx, cy, cx + cr, cy);
                ctx.closePath();
                ctx.fill();
                ctx.stroke();

                // --- Cylinder interior (hollow bore) ---
                ctx.fillStyle = "#CFD8DC";
                ctx.fillRect(cx + 4, cy + 4, cw - 8, ch - 8);

                // --- Cooling fins on top ---
                ctx.strokeStyle = "#78909C";
                ctx.lineWidth = 1.5;
                var finY = cy - 9;
                for (var fi = 0; fi < 6; fi++) {
                    var fx = cx + 5 + fi * 11;
                    ctx.beginPath();
                    ctx.moveTo(fx, finY);
                    ctx.lineTo(fx, finY + 7);
                    ctx.stroke();
                }

                // --- Inlet pipe (bottom-left) ---
                ctx.fillStyle = "#90A4AE";
                ctx.fillRect(cx + 6, cy + ch, 10, 14);
                ctx.fillStyle = "#546E7A";
                ctx.fillRect(cx + 6, cy + ch, 10, 3);

                // --- Outlet pipe (top-right) ---
                ctx.fillStyle = "#90A4AE";
                ctx.fillRect(cx + cw - 16, cy - 10, 10, 10);
                ctx.fillStyle = "#546E7A";
                ctx.fillRect(cx + cw - 16, cy - 10, 10, 3);

                // --- Pressure gauge face ---
                var gx = 44, gy = 18, gr = 10;
                ctx.fillStyle = "#ECEFF1";
                ctx.strokeStyle = "#90A4AE";
                ctx.lineWidth = 1.5;
                ctx.beginPath();
                ctx.arc(gx, gy, gr, 0, Math.PI * 2);
                ctx.fill();
                ctx.stroke();

                // Gauge scale marks
                ctx.strokeStyle = "#546E7A";
                ctx.lineWidth = 1;
                for (var gi = 0; gi < 5; gi++) {
                    var ang = -0.7 * Math.PI + gi * 0.35 * Math.PI;
                    var ir = 7.5, or = 9.5;
                    ctx.beginPath();
                    ctx.moveTo(gx + Math.cos(ang) * ir, gy + Math.sin(ang) * ir);
                    ctx.lineTo(gx + Math.cos(ang) * or, gy + Math.sin(ang) * or);
                    ctx.stroke();
                }

                // --- Crank wheel (right of cylinder) ---
                var crankX = 92, crankY = 49, crankR = 7;
                ctx.fillStyle = "#90A4AE";
                ctx.strokeStyle = "#546E7A";
                ctx.lineWidth = 1;
                ctx.beginPath();
                ctx.arc(crankX, crankY, crankR, 0, Math.PI * 2);
                ctx.fill();
                ctx.stroke();

                // Crank center dot
                ctx.fillStyle = "#37474F";
                ctx.beginPath();
                ctx.arc(crankX, crankY, 2, 0, Math.PI * 2);
                ctx.fill();
            }
        }

        // === Piston (animated reciprocating) ===
        Rectangle {
            id: piston
            x: 22 + pistonOffset
            y: 36
            width: 10
            height: 26
            radius: 2
            color: "#546E7A"
            border.width: 1
            border.color: "#37474F"

            property real pistonOffset: 0
            // 显式动画（非值源）：`property real pistonOffset: 0` 已是对本属性的**绑定**，而 QML 规定
            // **值源与绑定不可并存**（qmllint `duplicate-property-binding`）⇒ 原 `SequentialAnimation on
            // pistonOffset` 写法会静默禁用其中之一（动画或初值）。改为显式动画后初值绑定与动画同时成立
            // （D121-b=A；子动画显式指定 target/property，避免组继承歧义）。
            SequentialAnimation {
                running: root.isRunning
                loops: Animation.Infinite
                NumberAnimation {
                    target: piston; property: "pistonOffset"
                    from: 0; to: 54;
                    duration: Math.max(200, 1200 - root.speed * 0.4);
                    easing.type: Easing.Linear
                }
                NumberAnimation {
                    target: piston; property: "pistonOffset"
                    from: 54; to: 0;
                    duration: Math.max(200, 1200 - root.speed * 0.4);
                    easing.type: Easing.Linear
                }
            }
        }

        // === Piston rod (connects piston to crank) ===
        Rectangle {
            id: rod
            x: piston.x + 10
            y: 47.5
            width: Math.max(4, 92 - x)
            height: 3
            radius: 1
            color: "#78909C"
        }

        // === Crank pin (rotates on crank wheel) ===
        Rectangle {
            id: crankPin
            width: 4
            height: 4
            radius: 2
            color: "#37474F"

            property real crankAngle: 0
            x: 92 + 5 * Math.cos(crankAngle * Math.PI / 180) - 2
            y: 49 + 5 * Math.sin(crankAngle * Math.PI / 180) - 2

            SequentialAnimation {
                running: root.isRunning
                loops: Animation.Infinite
                NumberAnimation {
                    target: crankPin; property: "crankAngle"
                    from: 0; to: 360;
                    duration: Math.max(500, 2000 - root.speed * 0.5);
                    easing.type: Easing.Linear
                }
            }
        }

        // === Pressure gauge needle ===
        Item {
            x: 44
            y: 18

            Rectangle {
                id: needle
                x: -1
                y: -8
                width: 2
                height: 8
                radius: 1
                color: "#E53935"
                antialiasing: true

                transform: Rotation {
                    origin.x: 1
                    origin.y: 8
                    angle: -135 + Math.min(root.pressure / 2.5, 1) * 270
                }
            }
        }

        // === Gauge value label ===
        Text {
            x: 36
            y: 28
            text: root.pressure.toFixed(1)
            font.pixelSize: 7
            color: "#37474F"
            width: 16
            horizontalAlignment: Text.AlignHCenter
        }

        // === Data overlay (top-right) ===
        Column {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 4
            spacing: 2

            Text {
                text: root.pressure.toFixed(2) + " MPa"
                font.pixelSize: 8
                font.bold: true
                color: currentState === 2 ? "#FF0000" : "#616161"
            }
            Text {
                text: root.flowRate.toFixed(1) + " m³/min"
                font.pixelSize: 8
                color: currentState === 2 ? "#FF0000" : "#616161"
            }
            Text {
                text: root.temperature.toFixed(0) + "°C"
                font.pixelSize: 8
                color: root.temperature > 80 ? "#FF0000" : "#616161"
            }
        }

        // === Alarm indicator (top-left flashing) ===
        Rectangle {
            visible: root.hasAlarm
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.margins: 4
            width: 6
            height: 6
            radius: 3
            color: "#FF0000"

            SequentialAnimation on opacity {
                loops: Animation.Infinite
                NumberAnimation { from: 1; to: 0.3; duration: 500; easing.type: Easing.Linear }
                NumberAnimation { from: 0.3; to: 1; duration: 500; easing.type: Easing.Linear }
            }
        }

        // === State indicator dot (bottom-right) ===
        Rectangle {
            anchors.bottom: parent.bottom
            anchors.right: parent.right
            anchors.margins: 3
            width: 7
            height: 7
            radius: 3.5
            color: currentState === 0 ? "#00FF7F"
                 : currentState === 2 ? "#FF0000"
                 : currentState === 3 ? "#FFA500"
                 : "#808080"
        }

        // === Running indicator (bottom-left) ===
        Rectangle {
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.margins: 3
            width: 6
            height: 6
            radius: 3
            color: root.isRunning ? "#4CAF50" : "#9E9E9E"
        }
    }

    // === Label ===
    Text {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottomMargin: 2
        text: "压缩机"
        font.pixelSize: 11
        font.bold: true
        color: currentState === 1 ? "#808080"
             : currentState === 2 ? "#FF0000"
             : "#333333"
    }
}
