pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import "../theme/ThemeTokens.qml"

Item {
    id: root

    // === Legacy API (backward compatible) ===
    property url videoSource: ""
    property bool isOnline: false
    property real ptzPan: 0.0
    property real ptzTilt: 0.0
    property real ptzZoom: 1.0
    property var presets: []
    property bool isRecording: false
    property int currentState: 0

    // === New API ===
    property int layoutMode: 1          // 1=single, 4=2x2 grid, 9=3x3 grid
    property var panelStates: []        // array of state values per panel (0=online, 1=offline, 2=alarm, 3=warning)
    property var panelLabels: []        // array of label strings per panel
    property var panelSources: []       // array of video source URLs per panel
    property color cameraBg: "#1a1a1a"
    property color containerBg: "#1a1a2e"

    implicitWidth: 200
    implicitHeight: 160

    // ── State color helpers ──────────────────────────────────────────────────
    function borderColor(state) {
        switch (state) {
            case 0:  return "#00FF7F"   // normal/online  → green
            case 1:  return "#808080"   // offline        → gray
            case 2:  return "#FF0000"   // alarm/error    → red
            case 3:  return "#FFA500"   // warning        → orange
            default: return "#808080"
        }
    }

    function containerBgColor(state) {
        switch (state) {
            case 2:  return "#FFEBEE"
            case 3:  return "#FFF8E1"
            default: return "#F5F5F5"
        }
    }

    function dotColor(state) {
        switch (state) {
            case 0:  return "#00FF7F"   // online  → green
            case 1:  return "#FF0000"   // offline → red
            case 2:  return "#FFA500"   // error   → orange
            case 3:  return "#FFA500"   // warning → orange
            default: return "#808080"
        }
    }

    // ── Effective panel data (fallback to legacy properties) ─────────────────
    readonly property int _panelCount: layoutMode
    readonly property var _states:  panelStates.length  > 0 ? panelStates  : [currentState]
    readonly property var _labels:  panelLabels.length  > 0 ? panelLabels  : ["摄像头"]
    readonly property var _sources: panelSources.length > 0 ? panelSources : [videoSource]

    function _getState(idx)  { return idx < _states.length  ? _states[idx]  : 0 }
    function _getLabel(idx)  { return idx < _labels.length  ? _labels[idx]  : ("摄像头 " + (idx + 1)) }
    function _getSource(idx) { return idx < _sources.length ? _sources[idx] : "" }

    readonly property int _cols: layoutMode === 9 ? 3 : layoutMode === 4 ? 2 : 1
    readonly property int _rows: layoutMode === 9 ? 3 : layoutMode === 4 ? 2 : 1

    // ── Main container ───────────────────────────────────────────────────────
    Rectangle {
        id: container
        anchors.fill: parent
        radius: 8
        color: containerBgColor(currentState)
        border.width: 2
        border.color: borderColor(currentState)

        // ── Panel grid ───────────────────────────────────────────────────────
        Grid {
            id: panelGrid
            anchors.fill: parent
            anchors.margins: 2
            anchors.topMargin: 34   // leave room for toolbar overlay
            spacing: 3

            columns: root._cols
            rows: root._rows

            Repeater {
                model: root._panelCount

                delegate: Rectangle {
                    required property int index

                    readonly property int _panelState: root._getState(index)

                    width:  (panelGrid.width  - (panelGrid.columns - 1) * panelGrid.spacing) / panelGrid.columns
                    height: (panelGrid.height - (panelGrid.rows    - 1) * panelGrid.spacing) / panelGrid.rows
                    radius: 6
                    color:  root.containerBgColor(_panelState)
                    border.width: 2
                    border.color: root.borderColor(_panelState)
                    clip: true

                    // Video area (dark inner)
                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: 3
                        radius: 4
                        color: root.cameraBg

                        // ── Status dot (top-right) ──
                        Rectangle {
                            anchors.top: parent.top
                            anchors.right: parent.right
                            anchors.margins: 4
                            width: 10
                            height: 10
                            radius: 5
                            color: root.dotColor(_panelState)

                            Rectangle {
                                anchors.centerIn: parent
                                width: 6; height: 6; radius: 3
                                color: root.dotColor(_panelState)
                                opacity: 0.3
                            }

                            Behavior on color { ColorAnimation { duration: 200 } }
                        }

                        // ── Recording indicator (top-left) ──
                        Rectangle {
                            anchors.top: parent.top
                            anchors.left: parent.left
                            anchors.margins: 4
                            width: 8; height: 8; radius: 4
                            color: root.isRecording ? "#F44336" : "transparent"
                            SequentialAnimation on color {
                                running: root.isRecording
                                loops: Animation.Infinite
                                ColorAnimation { to: "#FFFFFF"; duration: 500 }
                                ColorAnimation { to: "#F44336"; duration: 500 }
                            }
                        }

                        // ── Placeholder text ──
                        Text {
                            anchors.centerIn: parent
                            text: {
                                if (root._getSource(index) === "") return "无视频信号"
                                if (_panelState !== 0) return "无视频信号"
                                return "视频画面"
                            }
                            font.pixelSize: 12
                            color: _panelState === 0 ? "#4CAF50" : "#9E9E9E"
                            opacity: 0.8
                        }

                        // ── PTZ overlay ──
                        Text {
                            anchors.bottom: parent.bottom
                            anchors.left: parent.left
                            anchors.margins: 4
                            text: "PTZ: " + root.ptzPan.toFixed(0) + "\u00B0 " + root.ptzTilt.toFixed(0) + "\u00B0"
                            font.pixelSize: 9
                            color: "#9E9E9E"
                            visible: root.layoutMode === 1
                        }
                    }

                    // ── Panel label ──
                    Text {
                        anchors.bottom: parent.bottom
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottomMargin: -1
                        text: root._getLabel(index)
                        font.pixelSize: 10
                        font.bold: true
                        color: _panelState === 1            ? "#808080"
                             : _panelState === 2            ? "#FF0000"
                             : _panelState === 3            ? "#FFA500"
                             :                                "#333333"
                    }
                }
            }
        }
    }

    // ── Layout-switching toolbar (overlay at top) ────────────────────────────
    Rectangle {
        id: toolbar
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.topMargin: 5
        width: 130
        height: 24
        radius: 4
        color: "#CC1a1a2e"
        border.width: 1
        border.color: "#333355"

        Row {
            anchors.centerIn: parent
            spacing: 6

            Repeater {
                model: [1, 4, 9]

                Rectangle {
                    required property int modelData

                    width: 30
                    height: 18
                    radius: 3
                    color: root.layoutMode === modelData ? "#00FF7F" : "#333355"
                    opacity: root.layoutMode === modelData ? 1.0 : 0.7

                    Text {
                        anchors.centerIn: parent
                        text: modelData + (modelData === 1 ? "×1" : modelData === 4 ? "×2" : "×3")
                        color: root.layoutMode === modelData ? "#0a0a1a" : "#AABBCC"
                        font.pixelSize: 10
                        font.bold: true
                    }

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.layoutMode = modelData
                    }

                    Behavior on color { ColorAnimation { duration: 150 } }
                }
            }
        }
    }
}
