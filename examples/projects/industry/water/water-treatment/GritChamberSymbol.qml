/*!
    \qmltype GritChamberSymbol
    \brief 沉砂池设备图元

    P&ID hybrid scene equipment symbol.
    QML Item-based (scene-graph batched), not Canvas-drawn.
    Trapezoid body (wider-top deposition zone) + swirl indicator for grit removal.
*/

import QtQuick 2.15

Item {
    id: root

    /* ----- Position ----- */
    property int symX: 0
    property int symY: 0
    x: symX
    y: symY

    /* ----- Size ----- */
    property int symW: 150
    property int symH: 100
    width: symW
    height: symH

    /* ----- Equipment status ----- */
    property string equipmentStatus: "normal"
    readonly property color statusColor: {
        switch (equipmentStatus) {
            case "normal":  return "#3ee8ff";
            case "offline": return "#666666";
            case "alarm":   return "#ff4444";
            case "warning": return "#ffaa00";
            default:        return "#3ee8ff";
        }
    }

    /* ----- Dimensions ----- */
    readonly property int bodyH: symH - 20
    readonly property int bodyW: symW
    readonly property real topRatio: 0.55   // trapezoid top narrower than bottom

    /* ----- Background ----- */
    Rectangle {
        id: bgRect
        x: 0; y: 0
        width: bodyW
        height: bodyH
        color: "#2a073042"
        border.width: 2
        border.color: statusColor
        radius: 4
    }

    /* ----- Trapezoid body (narrow top, wide bottom) ----- */
    Item {
        x: 6; y: 6
        width: bodyW - 12
        height: bodyH - 12
        clip: true

        // Zone 1 — upper narrower section (inlet zone)
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 0
            width: parent.width * topRatio
            height: parent.height * 0.28
            color: "#18044a55"
            border.width: 1
            border.color: {
                switch (equipmentStatus) {
                    case "normal":  return "#1a3ee8ff";
                    case "offline": return "#1a666666";
                    case "alarm":   return "#1aff4444";
                    case "warning": return "#1affaa00";
                    default:        return "#1a3ee8ff";
                }
            }
        }

        // Zone 2 — middle transition
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height * 0.26
            width: parent.width * (topRatio + 0.17)
            height: parent.height * 0.22
            color: "#15073555"
            border.width: 1
            border.color: {
                switch (equipmentStatus) {
                    case "normal":  return "#253ee8ff";
                    case "offline": return "#25666666";
                    case "alarm":   return "#25ff4444";
                    case "warning": return "#25ffaa00";
                    default:        return "#253ee8ff";
                }
            }
        }

        // Zone 3 — bottom wider deposition zone
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height * 0.45
            width: parent.width
            height: parent.height * 0.55
            color: "#12022a40"
            border.width: 1
            border.color: Qt.darker(statusColor, 1.2)
            opacity: 0.8
        }

        /* ----- Grit settlement layer (bottom strip) ----- */
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height - 10
            width: parent.width - 4
            height: 8
            color: "#50606060"
            radius: 2
            opacity: 0.7
        }
    }

    /* ----- Slanted side walls (visual trapezoid) ----- */
    // Left wall
    Rectangle {
        x: 6
        y: 6
        width: 2
        height: bodyH - 12
        color: statusColor
        opacity: 0.15
    }
    // Right wall
    Rectangle {
        x: bodyW - 8
        y: 6
        width: 2
        height: bodyH - 12
        color: statusColor
        opacity: 0.15
    }

    /* ----- Swirl indicator (curved arrow / spiral) ----- */
    Item {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: -8
        width: 30; height: 30

        // Outer ring
        Rectangle {
            anchors.centerIn: parent
            width: 28; height: 28; radius: 14
            color: "transparent"
            border.width: 2
            border.color: statusColor
            opacity: 0.7
        }

        // Inner swirl arcs (3 nested rotated semi-circles)
        Rectangle {
            x: 3; y: 3
            width: 22; height: 22; radius: 11
            color: "transparent"
            border.width: 2
            border.color: statusColor
            opacity: 0.5
            rotation: 30
            transformOrigin: Item.Center
        }
        Rectangle {
            x: 7; y: 7
            width: 14; height: 14; radius: 7
            color: "transparent"
            border.width: 1.5
            border.color: statusColor
            opacity: 0.4
            rotation: 60
            transformOrigin: Item.Center
        }

        // Swirl arrow tip (small triangle approximated by rect)
        Rectangle {
            x: 13; y: -2
            width: 4; height: 4
            rotation: 45
            color: statusColor
            opacity: 0.8
        }
    }

    /* ----- Flow direction indicator (top-center arrow) ----- */
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 8
        width: 2; height: 8
        color: statusColor
        opacity: 0.5
    }

    /* ----- Status dot (top-right) ----- */
    Rectangle {
        id: statusDot
        x: bgRect.width - 12
        y: 4
        width: 8; height: 8
        radius: 4
        color: statusColor
    }

    /* ----- Label ----- */
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: bodyH + 2
        text: "沉砂池"
        font.pixelSize: 11
        color: "#cccccc"
        horizontalAlignment: Text.AlignHCenter
    }
}
