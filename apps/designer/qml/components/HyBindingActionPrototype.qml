pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"
import "../components"
import "../prototype/binding-action/components" as BAct

import "../../../common/qml/theme" as SharedTokens
Dialog {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: root
    modal: true
    closePolicy: Popup.NoAutoClose
    width: 900
    height: 600
    padding: 0

    // Dark overlay background
    background: Rectangle {
        color: HyDesignerPageTheme.bgDark
        radius: 8
    }

    // Content
    contentItem: ColumnLayout {
        spacing: 0

        // Title bar
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 48
            color: "transparent"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16; anchors.rightMargin: 12

                Label {
                    text: "绑定与动作"
                    color: HyDesignerPageTheme.ink
                    font.pixelSize: 16
                    font.bold: true
                }

                Item { Layout.fillWidth: true }

                Button {
                    text: "✕"
                    flat: true
                    font.pixelSize: 18
                    onClicked: root.close()
                    contentItem: Text {
                        text: parent.text
                        color: HyDesignerPageTheme.muted
                        font.pixelSize: 18
                    }
                    background: Rectangle {
                        radius: 4
                        color: parent.hovered ? "#33ffffff" : "transparent"
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: HyDesignerPageTheme.border
        }

        // Content area: 2-column layout
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 16
            spacing: 12
            
            // Left: Event list
            BAct.HyEventListPanel {
                Layout.preferredWidth: 200
                Layout.fillHeight: true
            }
            
            // Right: Action config form
            BAct.HyActionConfigForm {
                Layout.fillWidth: true
                Layout.fillHeight: true
            }
        }

        // Bottom bar
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 48
            color: "transparent"

            Rectangle {
                width: parent.width
                height: 1
                color: HyDesignerPageTheme.border
            }

            RowLayout {
                anchors.centerIn: parent
                spacing: 12

                Item { Layout.fillWidth: true }

                Button {
                    text: "取消"
                    flat: true
                    onClicked: root.close()
                    contentItem: Text { text: parent.text; color: HyDesignerPageTheme.muted }
                }

                Button {
                    text: "确定"
                    contentItem: Text { text: parent.text; color: HyDesignerPageTheme.onAccentText }
                    background: Rectangle { radius: 4; color: HyDesignerPageTheme.primaryBlue }
                }
            }
        }
    }
}
