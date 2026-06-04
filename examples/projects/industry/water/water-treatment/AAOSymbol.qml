/*!
    \qmltype AAOSymbol
    \brief AAO biochemical tank (AAO生化池) equipment symbol for water treatment P&ID.

    Three vertical zones (anaerobic / anoxic / aerobic) with zone labels.
    Animated aeration bubbles in the aerobic zone controlled by aerationActive.
    Hybrid scene: QML Item (scene-graph batched), no Canvas.
*/

import QtQuick 2.15

Item {
    id: root
    width: symW + 8
    height: symH + 20

    /* ----- Public properties ----- */
    property int symX: 0
    property int symY: 0
    property int symW: 240
    property int symH: 140
    property string equipmentStatus: "normal"
    property bool aerationActive: true

    /* ----- Color helper ----- */
    function statusColor() {
        switch (equipmentStatus) {
            case "offline": return "#666666";
            case "alarm":   return "#ff4444";
            case "warning": return "#ffaa00";
            default:        return "#3ee8ff";
        }
    }

    /* ----- Body background ----- */
    Rectangle {
        id: body
        x: (root.width - symW) / 2
        y: 0
        width: symW
        height: symH
        radius: 4
        color: "#2a073042"
        border.width: 2
        border.color: root.statusColor()

        /* ----- Zone 1: Anaerobic (厌氧) — 30% ----- */
        Rectangle {
            id: zoneAnaerobic
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            width: parent.width * 0.30
            color: "#1a3ee8ff"
            Text {
                anchors.centerIn: parent
                text: "厌氧"
                font.pixelSize: 12
                color: "#ffffff"
                horizontalAlignment: Text.AlignHCenter
            }
        }

        /* ----- Zone 2: Anoxic (缺氧) — 35% ----- */
        Rectangle {
            id: zoneAnoxic
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.left: zoneAnaerobic.right
            width: parent.width * 0.35
            color: "#2a3ee8ff"
            Text {
                anchors.centerIn: parent
                text: "缺氧"
                font.pixelSize: 12
                color: "#ffffff"
                horizontalAlignment: Text.AlignHCenter
            }
        }

        /* ----- Zone 3: Aerobic (好氧) — 35% ----- */
        Rectangle {
            id: zoneAerobic
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.left: zoneAnoxic.right
            width: parent.width * 0.35
            color: "#3a3ee8ff"

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 4
                text: "好氧"
                font.pixelSize: 12
                color: "#ffffff"
                horizontalAlignment: Text.AlignHCenter
            }

            /* ----- Aeration bubbles ----- */
            Item {
                id: bubbleContainer
                anchors.fill: parent

                property var bubbleY: [0, 0, 0, 0, 0]
                property var bubbleSpeed: [1.2, 0.9, 1.5, 0.7, 1.1]

                Repeater {
                    model: 5

                    Rectangle {
                        id: bubble
                        x: index * (zoneAerobic.width * 0.18) + 10
                        y: bubbleContainer.bubbleY[index]
                        width: 8
                        height: 8
                        radius: 4
                        color: "#ffffff"
                        opacity: 0.5
                        visible: root.aerationActive
                    }
                }

                Timer {
                    id: bubbleTimer
                    interval: 50
                    running: root.aerationActive
                    repeat: true
                    onTriggered: {
                        for (var i = 0; i < 5; i++) {
                            bubbleContainer.bubbleY[i] -= bubbleContainer.bubbleSpeed[i]
                            if (bubbleContainer.bubbleY[i] < -10) {
                                bubbleContainer.bubbleY[i] = zoneAerobic.height + 4
                            }
                        }
                    }
                }
            }
        }
    }

    /* ----- Status dot (top-right) ----- */
    Rectangle {
        x: body.x + body.width - 12
        y: body.y + 4
        width: 8
        height: 8
        radius: 4
        color: root.statusColor()
    }

    /* ----- Label ----- */
    Text {
        anchors.horizontalCenter: body.horizontalCenter
        y: symH + 4
        text: "AAO生化池"
        font.pixelSize: 12
        color: "#ffffff"
        horizontalAlignment: Text.AlignHCenter
    }
}
