pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// T6-1 提取：总览页（原 HyDesignerWindow.qml 的 overviewPage）
import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    anchors.fill: parent
    color: Qt.darker(panel, 1.08)
    clip: true

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Back button bar
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 40
            color: panel
            border.width: 1
            border.color: border

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 8

                Button {
                    text: "← 回到欢迎页"
                    implicitHeight: 28
                    flat: true
                    contentItem: Text {
                        text: parent.text
                        color: highlight
                        font.pixelSize: 12
                        font.family: "Segoe UI"
                    }
                    background: Rectangle {
                        radius: 4
                        color: parent.hovered ? tokens.pageSurfacePanelRaised : "transparent"
                    }
                    onClicked: designerState = "welcome"
                }

                Item { Layout.fillWidth: true }

                Text {
                    text: "Huayan Designer · 煤矿皮带运输总览"
                    color: muted
                    font.pixelSize: 12
                    font.family: "Segoe UI"
                    font.bold: true
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            DesignerOverviewScene {
                id: overviewScene
                anchors.centerIn: parent
                width: 1920
                height: 1080
                scale: Math.min(parent.width / 1920, parent.height / 1080)
                inkColor: designerWindow.ink
                mutedInkColor: designerWindow.mutedInk
                panelColor: designerWindow.panel
                panelAltColor: designerWindow.panelAlt
                panelSoftColor: designerWindow.panelSoft
                borderColor: designerWindow.border
                accentColor: designerWindow.accent
                highlightColor: designerWindow.highlight
                headingFontFamily: designerWindow.headingFont
                bodyFontFamily: designerWindow.bodyFont
                monoFontFamily: designerWindow.monoFont
            }
        }
    }
}
