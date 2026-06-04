/*!
    \qmltype PrimaryClarifierSymbol
    \brief Primary clarifier (初沉池) equipment symbol for water treatment P&ID.

    Circular design with radial scraper arms, center inlet pipe indicator,
    and status-driven border coloring.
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

    /* ----- Scraper arm 1 (0°) ----- */
    Rectangle {
        width: body.radius * 1.8
        height: 4
        color: "#80ffffff"
        x: body.width / 2 - width / 2
        y: body.height / 2 - height / 2
        transform: Rotation {
            angle: 0
            origin.x: body.width / 2
            origin.y: body.height / 2
        }
    }

    /* ----- Scraper arm 2 (45°) ----- */
    Rectangle {
        width: body.radius * 1.8
        height: 4
        color: "#80ffffff"
        x: body.width / 2 - width / 2
        y: body.height / 2 - height / 2
        transform: Rotation {
            angle: 45
            origin.x: body.width / 2
            origin.y: body.height / 2
        }
    }

    /* ----- Scraper arm 3 (90°) ----- */
    Rectangle {
        width: body.radius * 1.8
        height: 4
        color: "#80ffffff"
        x: body.width / 2 - width / 2
        y: body.height / 2 - height / 2
        transform: Rotation {
            angle: 90
            origin.x: body.width / 2
            origin.y: body.height / 2
        }
    }

    /* ----- Scraper arm 4 (135°) ----- */
    Rectangle {
        width: body.radius * 1.8
        height: 4
        color: "#80ffffff"
        x: body.width / 2 - width / 2
        y: body.height / 2 - height / 2
        transform: Rotation {
            angle: 135
            origin.x: body.width / 2
            origin.y: body.height / 2
        }
    }

    /* ----- Center hub / inlet pipe indicator ----- */
    Rectangle {
        x: body.width / 2 - 8 + (root.width - symW) / 2
        y: body.height / 2 - 8
        width: 16
        height: 16
        radius: 8
        color: root.statusColor()
        opacity: 0.8

        Rectangle {
            anchors.centerIn: parent
            width: 8
            height: 8
            radius: 4
            color: "#1a073042"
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
        text: "初沉池"
        font.pixelSize: 12
        color: "#ffffff"
        horizontalAlignment: Text.AlignHCenter
    }
}
