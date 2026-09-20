pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    property int speed: 0
    property bool isRunning: false
    property int currentState: 0
    property bool hasAlarm: false
    property real temperature: 0.0

    implicitWidth: 120
    implicitHeight: 120

    /* ---------- outer casing ---------- */
    Rectangle {
        anchors.fill: parent
        radius: 60

        color: currentState === 0 ? "#E8F5E9" :
               currentState === 1 ? "#F5F5F5" :
               currentState === 2 ? "#FFEBEE" :
               currentState === 3 ? "#FFF8E1" : "#F5F5F5"

        border.width: 2
        border.color: currentState === 0 ? "#00FF7F" :
                      currentState === 1 ? "#808080" :
                      currentState === 2 ? "#FF0000" :
                      currentState === 3 ? "#FFA500" : "#808080"

        /* ---------- protection grille (concentric circles + radial spokes) ---------- */
        Canvas {
            id: grille
            anchors.centerIn: parent
            width: parent.width - 18
            height: parent.height - 18

            onPaint: {
                var ctx = getContext("2d");
                ctx.reset();
                var cx = width / 2;
                var cy = height / 2;
                var maxR = Math.min(width, height) / 2 - 2;

                // concentric circles
                ctx.strokeStyle = root.isRunning ? "#78909C" : "#BDBDBD";
                ctx.lineWidth = 1;
                var steps = 4;
                for (var i = 1; i <= steps; i++) {
                    var r = (maxR / steps) * i;
                    ctx.beginPath();
                    ctx.arc(cx, cy, r, 0, Math.PI * 2);
                    ctx.stroke();
                }

                // radial spokes
                ctx.strokeStyle = root.isRunning ? "#90A4AE" : "#CFD8DC";
                ctx.lineWidth = 0.5;
                for (var a = 0; a < 360; a += 30) {
                    var rad = a * Math.PI / 180;
                    ctx.beginPath();
                    ctx.moveTo(cx, cy);
                    ctx.lineTo(cx + maxR * Math.cos(rad), cy + maxR * Math.sin(rad));
                    ctx.stroke();
                }
            }

            // repaint grille when running state toggles
            Connections {
                target: root
                function onIsRunningChanged() { grille.requestPaint(); }
            }
        }

        /* ---------- mounting ring ---------- */
        Rectangle {
            anchors.centerIn: parent
            width: parent.width - 22
            height: parent.height - 22
            radius: (parent.width - 22) / 2
            color: "transparent"
            border.width: 1.5
            border.color: "#B0BEC5"
        }

        /* ---------- 4 rotating blades ---------- */
        Item {
            id: bladeGroup
            anchors.centerIn: parent
            width: parent.width - 32
            height: parent.height - 32

            property real bladeAngle: 0
            property color bladeColor: root.currentState === 0 ? "#00AA55" :
                                        root.currentState === 1 ? "#BDBDBD" :
                                        root.currentState === 2 ? "#FF0000" :
                                        root.currentState === 3 ? "#FFA500" : "#00AA55"

            SequentialAnimation {
                running: root.isRunning
                loops: Animation.Infinite
                NumberAnimation {
                    target: bladeGroup; property: "bladeAngle"
                    from: 0; to: 360;
                    duration: Math.max(500, 3000 - root.speed * 2);
                    easing.type: Easing.Linear
                }
                onRunningChanged: {
                    if (!running) bladeAngle = 0;
                }
            }

            // Blade 1  —  0°
            Rectangle {
                anchors.centerIn: bladeGroup
                width: 10; height: 30; radius: 5
                color: bladeGroup.bladeColor
                transform: Rotation { origin.x: 5; origin.y: 15; angle: bladeGroup.bladeAngle }
                opacity: root.currentState === 1 ? 0.5 : 1.0
            }

            // Blade 2  —  90°
            Rectangle {
                anchors.centerIn: bladeGroup
                width: 10; height: 30; radius: 5
                color: bladeGroup.bladeColor
                transform: Rotation { origin.x: 5; origin.y: 15; angle: bladeGroup.bladeAngle + 90 }
                opacity: root.currentState === 1 ? 0.5 : 1.0
            }

            // Blade 3  —  180°
            Rectangle {
                anchors.centerIn: bladeGroup
                width: 10; height: 30; radius: 5
                color: bladeGroup.bladeColor
                transform: Rotation { origin.x: 5; origin.y: 15; angle: bladeGroup.bladeAngle + 180 }
                opacity: root.currentState === 1 ? 0.5 : 1.0
            }

            // Blade 4  —  270°
            Rectangle {
                anchors.centerIn: bladeGroup
                width: 10; height: 30; radius: 5
                color: bladeGroup.bladeColor
                transform: Rotation { origin.x: 5; origin.y: 15; angle: bladeGroup.bladeAngle + 270 }
                opacity: root.currentState === 1 ? 0.5 : 1.0
            }
        }

        /* ---------- center hub ---------- */
        Rectangle {
            anchors.centerIn: parent
            width: 22; height: 22; radius: 11
            color: root.currentState === 1 ? "#9E9E9E" :
                   root.currentState === 2 ? "#D32F2F" : "#555555"
            border.width: 1.5
            border.color: root.currentState === 1 ? "#757575" : "#333333"

            // hub indicator dot
            Rectangle {
                anchors.centerIn: parent
                width: 10; height: 10; radius: 5
                color: root.currentState === 0 ? "#00FF7F" :
                       root.currentState === 2 ? "#FF0000" :
                       root.currentState === 3 ? "#FFA500" : "#9E9E9E"
                visible: root.isRunning || root.currentState !== 1
            }
        }
    }

    /* ---------- speed overlay ---------- */
    Text {
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.topMargin: 4
        text: root.speed + " RPM"
        font.pixelSize: 10
        font.bold: true
        color: root.currentState === 2 ? "#FF0000" :
               root.currentState === 1 ? "#9E9E9E" : "#333333"
    }

    /* ---------- temperature overlay ---------- */
    Text {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.topMargin: 4
        anchors.rightMargin: 4
        text: root.temperature.toFixed(0) + "°C"
        font.pixelSize: 9
        color: root.temperature > 80 ? "#FF0000" :
               root.currentState === 1 ? "#9E9E9E" : "#616161"
    }

    /* ---------- alarm indicator (blinking) ---------- */
    Rectangle {
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        anchors.margins: 6
        width: 10; height: 10; radius: 5
        color: "#FF0000"
        visible: root.hasAlarm

        SequentialAnimation on opacity {
            loops: Animation.Infinite
            running: root.hasAlarm
            NumberAnimation { from: 1.0; to: 0.2; duration: 500 }
            NumberAnimation { from: 0.2; to: 1.0; duration: 500 }
        }
    }

    /* ---------- label ---------- */
    Text {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottomMargin: 2
        text: "风机"
        font.pixelSize: 11
        font.bold: true
        color: root.currentState === 1 ? "#9E9E9E" :
               root.currentState === 2 ? "#FF0000" : "#333333"
    }
}
