pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../shared/designtokens" as SharedTokens

Rectangle {
    id: root

    property bool bottomPanelVisible: true
    property string activeBottomPanel: "output"
    property string bottomPanelTitle: "Output"
    property string bottomPanelText: ""
    property var tokens: SharedTokens.HySharedDesignTokens {}
    property color panelColor: tokens.colorBgPanelAlt
    property color panelSoftColor: tokens.colorBgPanel
    property color borderColor: tokens.colorBorder
    property color inkColor: tokens.colorTextPrimary
    property color mutedInkColor: tokens.colorTextSecondary
    property color highlightColor: tokens.colorAccent
    property string bodyFontFamily: "Segoe UI"

    signal hideRequested()

    Layout.fillWidth: true
    Layout.preferredHeight: 136
    radius: tokens.radiusMd
    color: Qt.darker(panelColor, 1.08)
    border.width: tokens.borderThin
    border.color: borderColor

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: tokens.spaceMd
        spacing: tokens.spaceSm

        RowLayout {
            Layout.fillWidth: true
            spacing: tokens.spaceSm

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
                    radius: tokens.radiusSm
                    color: activeBottomPanel === modelData.key ? panelSoftColor : "transparent"
                    border.width: tokens.borderThin
                    border.color: activeBottomPanel === modelData.key ? highlightColor : borderColor

                    Text {
                        anchors.centerIn: parent
                        text: modelData.label
                        color: activeBottomPanel === modelData.key ? inkColor : mutedInkColor
                        font.pixelSize: tokens.fontSm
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
            Label { text: bottomPanelTitle; color: mutedInkColor; font.pixelSize: tokens.fontXs; font.family: bodyFontFamily }
            Button {
                id: hideButton
                text: "Hide"
                implicitWidth: 64
                onClicked: root.hideRequested()

                contentItem: Text {
                    text: hideButton.text
                    color: inkColor
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    font.pixelSize: root.tokens.fontXs
                    font.family: bodyFontFamily
                    font.bold: true
                }

                background: Rectangle {
                    radius: root.tokens.radiusSm
                    color: root.panelColor
                    border.width: root.tokens.borderThin
                    border.color: root.borderColor
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: tokens.radiusSm
            color: "#0b1219"
            border.width: tokens.borderThin
            border.color: "#162633"

            TextArea {
                anchors.fill: parent
                anchors.margins: tokens.spaceSm
                readOnly: true
                wrapMode: TextArea.WrapAnywhere
                text: bottomPanelText
                color: "#c4d2df"
                selectByMouse: true
                font.pixelSize: tokens.fontSm
                font.family: "Cascadia Mono"
                background: null
            }
        }
    }
}
