/*!
    \qmltype IntakeSymbol
    \brief 进水口/取水泵站设备图元

    P&ID hybrid scene equipment symbol.
    QML Item-based (scene-graph batched), not Canvas-drawn.
    Represents intake / pump station with pump arc and pipe inlet indicators.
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
    property int symW: 140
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

    /* ----- Background ----- */
    Rectangle {
        id: bodyBg
        x: 0; y: 0
        width: root.symW
        height: root.symH - 20  // leave room for label
        color: "#2a073042"
        border.width: 2
        border.color: statusColor
        radius: 4
    }

    /* ----- Pump casing arc (semi-circle on left) ----- */
    Rectangle {
        x: -4
        y: (bodyBg.height - 50) / 2
        width: 50; height: 50
        radius: 25
        color: "#1a073042"
        border.width: 2
        border.color: statusColor
    }

    /* ---- Pump impeller indicator (small circle inside pump arc) ---- */
    Rectangle {
        x: 6
        y: (bodyBg.height - 16) / 2
        width: 18; height: 18
        radius: 9
        color: statusColor
        opacity: 0.6
    }

    /* ---- Pump spokes (cross lines inside impeller) ---- */
    Rectangle {
        x: 6 + 8
        y: (bodyBg.height - 16) / 2
        width: 2; height: 18
        color: "#073042"
    }
    Rectangle {
        x: 6
        y: (bodyBg.height - 16) / 2 + 8
        width: 18; height: 2
        color: "#073042"
    }

    /* ----- Pipe inlet indicator (small rectangle on left) ----- */
    Rectangle {
        x: -8
        y: (bodyBg.height - 20) / 2 - 16
        width: 12; height: 8
        color: statusColor
        opacity: 0.7
    }
    Rectangle {
        x: -8
        y: (bodyBg.height - 20) / 2 + 8
        width: 12; height: 8
        color: statusColor
        opacity: 0.7
    }

    /* ----- Water flow direction arrows (inside body) ----- */
    // Flow arrow 1
    Rectangle {
        x: bodyBg.width - 42
        y: bodyBg.height / 2 - 6
        width: 6; height: 12
        color: statusColor
        opacity: 0.8
        rotation: 20
        transformOrigin: Item.Center
    }
    // Flow arrow 2
    Rectangle {
        x: bodyBg.width - 32
        y: bodyBg.height / 2 - 6
        width: 6; height: 12
        color: statusColor
        opacity: 0.6
        rotation: 20
        transformOrigin: Item.Center
    }
    // Flow arrow 3 (pipe exit)
    Rectangle {
        x: bodyBg.width - 4
        y: (bodyBg.height - 14) / 2
        width: 8; height: 14
        color: statusColor
        opacity: 0.7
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
        y: bodyBg.height + 2
        text: "进水口"
        font.pixelSize: 11
        color: "#cccccc"
        horizontalAlignment: Text.AlignHCenter
    }
}
