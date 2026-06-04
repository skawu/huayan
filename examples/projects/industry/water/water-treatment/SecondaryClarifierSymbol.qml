/*!
    \qmltype SecondaryClarifierSymbol
    \brief Secondary clarifier (二沉池) equipment symbol for water treatment P&ID.

    Circular design with sludge cone at center, effluent overflow weir ring,
    and scraper arm indicator.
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
    property int symW: 160
    property int symH: 140
    property string equipmentStatus: "normal"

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
        radius: Math.min(symW, symH) / 2
        color: "#2a073042"
        border.width: 2
        border.color: root.statusColor()
    }

    /* ----- Effluent overflow weir (thin ring near outer edge) ----- */
    Rectangle {
        x: body.x + 10
        y: body.y + 10
        width: body.width - 20
        height: body.height - 20
        radius: Math.min(width, height) / 2
        color: "transparent"
        border.width: 1
        border.color: "#603ee8ff"
    }

    /* ----- Sludge cone at center — layered triangles ----- */
    Rectangle {
        x: body.x + body.width * 0.35
        y: body.y + body.height * 0.65
        width: body.width * 0.30
        height: body.height * 0.30
        color: "#40ffffff"

        Rectangle {
            anchors.top: parent.verticalCenter
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width * 0.60
            height: parent.height * 0.45
            color: "#60ffffff"
        }

        Rectangle {
            anchors.top: parent.top
            anchors.topMargin: parent.height * 0.55
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width * 0.35
            height: parent.height * 0.35
            color: "#80ffffff"
        }
    }

    /* ----- Scraper arm indicator ----- */
    Rectangle {
        width: body.radius * 1.6
        height: 3
        color: "#99ffffff"
        x: body.x + body.width / 2 - width / 2
        y: body.y + body.height / 2 - height / 2
        transform: Rotation {
            angle: 30
            origin.x: body.width / 2
            origin.y: body.height / 2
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
        text: "二沉池"
        font.pixelSize: 12
        color: "#ffffff"
        horizontalAlignment: Text.AlignHCenter
    }
}
