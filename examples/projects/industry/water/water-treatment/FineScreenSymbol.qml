/*!
    \qmltype FineScreenSymbol
    \brief 细格栅设备图元

    P&ID hybrid scene equipment symbol.
    QML Item-based (scene-graph batched), not Canvas-drawn.
    Represents fine screen with denser vertical bar grid (10 bars, 5mm spacing).
    Visually distinguishable from coarse screen by bar density and lighter tone.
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
    readonly property int barCount: 10
    readonly property real barSpacing: (symW - 16) / (barCount + 1)
    readonly property real barWidth: 2

    /* ----- Background (slightly different shade to distinguish) ----- */
    Rectangle {
        id: bodyBg
        x: 0; y: 0
        width: root.symW
        height: bodyH
        color: "#28044a55"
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
        border.color: Qt.darker(statusColor, 1.3)
        opacity: 0.35
    }

    /* ----- Top rail ----- */
    Rectangle {
        x: 10
        y: 6
        width: symW - 20
        height: 3
        color: statusColor
        opacity: 0.4
        radius: 1
    }

    /* ----- Bottom rail ----- */
    Rectangle {
        x: 10
        y: bodyH - 9
        width: symW - 20
        height: 3
        color: statusColor
        opacity: 0.4
        radius: 1
    }

    /* ----- Vertical bars (10, dense spacing) ----- */
    Repeater {
        model: barCount
        delegate: Rectangle {
            x: 8 + barSpacing * (index + 1) - barWidth / 2
            y: 9
            width: barWidth
            height: bodyH - 18
            color: Qt.lighter(statusColor, 1.3)
            opacity: 0.4
        }
    }

    /* ----- Fine particle residue indicator (dots on bars) ----- */
    Repeater {
        model: barCount - 2
        delegate: Rectangle {
            x: 8 + barSpacing * (index + 2) + barWidth / 2
            y: 10 + (index * 5) % (bodyH - 26)
            width: 3; height: 1
            color: "#999999"
            opacity: 0.35
        }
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
        text: "细格栅"
        font.pixelSize: 11
        color: "#cccccc"
        horizontalAlignment: Text.AlignHCenter
    }
}
