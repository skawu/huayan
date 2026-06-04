/*!
    \qmltype CoarseScreenSymbol
    \brief 粗格栅设备图元

    P&ID hybrid scene equipment symbol.
    QML Item-based (scene-graph batched), not Canvas-drawn.
    Represents coarse screen with vertical bar grid (6 bars, 20mm spacing).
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
    property int symW: 130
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
    readonly property int barCount: 6
    readonly property real barSpacing: (symW - 16) / (barCount + 1)
    readonly property real barWidth: 3

    /* ----- Background ----- */
    Rectangle {
        id: bodyBg
        x: 0; y: 0
        width: root.symW
        height: bodyH
        color: "#2a073042"
        border.width: 2
        border.color: statusColor
        radius: 4
    }

    /* ----- Screen frame (inner border) ----- */
    Rectangle {
        x: 6
        y: (bodyH - (bodyH - 16)) / 2
        width: symW - 12
        height: bodyH - 8
        color: "transparent"
        border.width: 1
        border.color: Qt.darker(statusColor, 1.5)
        opacity: 0.4
    }

    /* ----- Top horizontal bar ----- */
    Rectangle {
        x: 10
        y: 6
        width: symW - 20
        height: 4
        color: statusColor
        opacity: 0.5
        radius: 1
    }

    /* ----- Bottom horizontal bar ----- */
    Rectangle {
        x: 10
        y: bodyH - 10
        width: symW - 20
        height: 4
        color: statusColor
        opacity: 0.5
        radius: 1
    }

    /* ----- Vertical bars (6, evenly spaced) ----- */
    Repeater {
        model: barCount
        delegate: Rectangle {
            x: 8 + barSpacing * (index + 1) - barWidth / 2
            y: 10
            width: barWidth
            height: bodyH - 20
            color: Qt.darker(statusColor, 1.3)
            opacity: 0.6
        }
    }

    /* ----- Screen debris indicator (wavy pattern on top) ----- */
    Rectangle {
        id: debris1
        x: 14 + barSpacing
        y: 8
        width: barSpacing * 1.2
        height: 3
        color: "#888888"
        opacity: 0.5
        radius: 1
        rotation: 5
    }
    Rectangle {
        x: 14 + barSpacing * 2
        y: 7
        width: barSpacing * 0.8
        height: 2
        color: "#777777"
        opacity: 0.4
        radius: 1
        rotation: -3
    }

    /* ----- Status dot (top-right) ----- */
    Rectangle {
        id: statusDot
        x: bodyBg.width - 12
        y: 4
        width: 8; height: 8
        radius: 4
        color: statusColor
    }

    /* ----- Label ----- */
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: bodyH + 2
        text: "粗格栅"
        font.pixelSize: 11
        color: "#cccccc"
        horizontalAlignment: Text.AlignHCenter
    }
}
