pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property bool bottomPanelVisible: true
    property string activeBottomPanel: "output"
    property string bottomPanelTitle: "Output"
    property string bottomPanelText: ""
    property color panelColor: "#102637"
    property color panelSoftColor: "#153a54"
    property color borderColor: "#214767"
    property color inkColor: "#dbe8f2"
    property color mutedInkColor: "#7e97ac"
    property color highlightColor: "#2dc6ff"
    property string bodyFontFamily: "Segoe UI"

    signal hideRequested()

    Layout.fillWidth: true
    Layout.preferredHeight: 136
    radius: 10
    color: Qt.darker(panelColor, 1.08)
    border.width: 1
    border.color: borderColor

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Repeater {
                model: [
                    { key: "output", label: "Output" },
                    { key: "problems", label: "Problems" },
                    { key: "validation", label: "Validation" },
                    { key: "logs", label: "Logs" }
                ]

                delegate: Rectangle {
                    required property var modelData
                    implicitWidth: 92
                    implicitHeight: 28
                    radius: 8
                    color: activeBottomPanel === modelData.key ? panelSoftColor : "transparent"
                    border.width: 1
                    border.color: activeBottomPanel === modelData.key ? highlightColor : borderColor

                    Text {
                        anchors.centerIn: parent
                        text: modelData.label
                        color: activeBottomPanel === modelData.key ? inkColor : mutedInkColor
                        font.pixelSize: 11
                        font.bold: activeBottomPanel === modelData.key
                        font.family: bodyFontFamily
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: root.activeBottomPanel = modelData.key
                    }
                }
            }

            Item { Layout.fillWidth: true }
            Label { text: bottomPanelTitle; color: mutedInkColor; font.pixelSize: 10; font.family: bodyFontFamily }
            CanvasButton { text: "Hide"; implicitWidth: 64; onClicked: root.hideRequested() }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 8
            color: "#0b1219"
            border.width: 1
            border.color: "#162633"

            TextArea {
                anchors.fill: parent
                anchors.margins: 8
                readOnly: true
                wrapMode: TextArea.WrapAnywhere
                text: bottomPanelText
                color: "#c4d2df"
                selectByMouse: true
                font.pixelSize: 11
                font.family: "Cascadia Mono"
                background: null
            }
        }
    }
}
