/*!
    \qmltype EffluentSymbol
    \brief Effluent outlet equipment symbol for water treatment P&ID scene.

    Hybrid scene-graph symbol (QML Item, no Canvas).
    Features a discharge pipe extending right from the body.

    Features:
    - Status-based border coloring (normal/offline/alarm/warning)
    - Discharge pipe extending right from body
    - Quality pass/fail checkmark indicator via qualityPass property
    - Flow direction arrow (pure QML Items — stacked Rectangles)
    - Status dot top-right
    - Chinese label below
*/

import QtQuick 2.15

Item {
    id: root

    /* ----- Position / size ----- */
    property int symX: 0
    property int symY: 0
    property int symW: 140
    property int symH: 100

    x: symX
    y: symY
    width: symW + 24   // extra space for discharge pipe
    height: symH + 22  // extra space for label

    /* ----- Equipment status ----- */
    property string equipmentStatus: "normal"
    // "normal" → cyan, "offline" → gray, "alarm" → red, "warning" → yellow

    /* ----- Quality pass indicator ----- */
    property bool qualityPass: true
    // true  → show green checkmark
    // false → show red X or hide

    /* ----- Internal: derive colors from status ----- */
    function _borderColor() {
        switch (equipmentStatus) {
            case "normal":  return "#3ee8ff";  // cyan
            case "offline": return "#666666";  // gray
            case "alarm":   return "#ff4444";  // red
            case "warning": return "#ffaa00";  // yellow/orange
            default:        return "#3ee8ff";
        }
    }

    function _dotColor() {
        switch (equipmentStatus) {
            case "normal":  return "#3ee8ff";
            case "offline": return "#666666";
            case "alarm":   return "#ff4444";
            case "warning": return "#ffaa00";
            default:        return "#3ee8ff";
        }
    }

    function _pipeColor() {
        return equipmentStatus === "offline" ? "#666666" : "#3ee8ff";
    }

    /* ================================================================
       Body (dark semi-transparent background with status border)
       ================================================================ */
    Rectangle {
        id: body
        x: 0; y: 0
        width: symW
        height: symH
        radius: 4
        color: "#2a073042"
        border.width: 2
        border.color: _borderColor()
    }

    /* ----- Status dot (top-right, 8px circle) ----- */
    Rectangle {
        id: statusDot
        x: symW - 14
        y: 8
        width: 8
        height: 8
        radius: 4
        color: _dotColor()
    }

    /* ================================================================
       Discharge pipe extending right from body
       ================================================================ */
    Rectangle {
        id: dischargePipe
        // Anchor to right edge of body, vertically centered
        x: symW
        y: (symH / 2) - 6
        width: 20
        height: 12
        radius: 2
        color: "#1a073042"
        border.width: 1.5
        border.color: _pipeColor()
    }

    /* ================================================================
       Flow direction arrow — right-pointing triangle using stacked Rectangles
       Each row is a Rectangle of increasing width, right-aligned within
       the arrow area, creating diagonal edges that form a triangle point.
       ================================================================ */
    Item {
        id: flowArrow
        x: 30
        y: 20
        width: 28
        height: 18

        // Row 0 — tip (narrowest, at the rightmost position)
        Rectangle {
            x: 22; y: 0
            width: 6; height: 3
            color: "#3ee8ff"
        }
        // Row 1
        Rectangle {
            x: 16; y: 3
            width: 12; height: 3
            color: "#3ee8ff"
        }
        // Row 2
        Rectangle {
            x: 10; y: 6
            width: 18; height: 3
            color: "#3ee8ff"
        }
        // Row 3
        Rectangle {
            x: 4; y: 9
            width: 24; height: 3
            color: "#3ee8ff"
        }
        // Row 4 — base (widest, at the leftmost position)
        Rectangle {
            x: 0; y: 12
            width: 28; height: 3
            color: "#3ee8ff"
        }

        // Arrow shaft (connects base to left side)
        Rectangle {
            x: -16; y: 12
            width: 20; height: 3
            color: "#3ee8ff"
        }
    }

    /* ================================================================
       Quality checkmark indicator
       ================================================================ */
    Text {
        id: qualityIndicator
        anchors.horizontalCenter: body.horizontalCenter
        y: 55
        text: qualityPass ? "✓" : "✗"
        font.pixelSize: 20
        font.bold: true
        color: qualityPass ? "#00ff88" : "#ff4444"
        font.family: "Microsoft YaHei, SimHei, sans-serif"
    }

    Text {
        id: qualityLabel
        anchors.horizontalCenter: body.horizontalCenter
        y: 78
        text: qualityPass ? "达标排放" : "水质异常"
        font.pixelSize: 9
        color: qualityPass ? "#00ff88" : "#ff4444"
        font.family: "Microsoft YaHei, SimHei, sans-serif"
    }

    /* ================================================================
       Chinese label below body
       ================================================================ */
    Text {
        id: label
        anchors.horizontalCenter: body.horizontalCenter
        y: symH + 5
        text: "出水口"
        font.pixelSize: 12
        font.bold: true
        color: "#e0e0e0"
        font.family: "Microsoft YaHei, SimHei, sans-serif"
    }
}
