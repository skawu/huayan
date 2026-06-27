pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"
import "../prototype/binding-action/components" as BAct

Item {
    id: root

    Rectangle {
        anchors.fill: parent
        color: HyPrototypeTheme.bgDarker
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ═══════════════════════════════════════════════
        // HEADER BAR
        // ═══════════════════════════════════════════════
        BAct.HyBindingHeaderBar {
            Layout.fillWidth: true
        }

        // ═══════════════════════════════════════════════
        // MAIN CONTENT — 3-column layout
        // ═══════════════════════════════════════════════
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // ── Left: Object Tree Panel ──
            BAct.HyObjectTreePanel {
                Layout.fillHeight: true
            }

            // ── Center: Binding Rules + Action Chains ──
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.margins: HyPrototypeTheme.marginPage
                spacing: HyPrototypeTheme.spacingSm + 2

                // Section title
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Text {
                        text: "绑定规则"
                        color: HyPrototypeTheme.ink
                        font.pixelSize: 16
                        font.bold: true
                        font.family: HyPrototypeTheme.headingFont
                    }

                    Item { Layout.fillWidth: true }

                    Text {
                        text: "+ 新建规则"
                        color: HyPrototypeTheme.highlight
                        font.pixelSize: 12
                        font.family: HyPrototypeTheme.bodyFont
                    }
                }

                // Binding rules table
                BAct.HyBindingRulesTable {
                    Layout.fillWidth: true
                }

                // Section title
                Text {
                    text: "动作链"
                    color: HyPrototypeTheme.ink
                    font.pixelSize: 16
                    font.bold: true
                    font.family: HyPrototypeTheme.headingFont
                    Layout.topMargin: HyPrototypeTheme.spacingSm
                }

                // Action chain panel (fills remaining space)
                BAct.HyActionChainPanel {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                }
            }

            // ── Right: Action Config Form ──
            Rectangle {
                Layout.preferredWidth: 320
                Layout.fillHeight: true
                color: HyPrototypeTheme.panel
                border.width: 1
                border.color: HyPrototypeTheme.border

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyPrototypeTheme.marginPage
                    spacing: HyPrototypeTheme.spacingSm

                    Text {
                        text: "动作配置"
                        color: HyPrototypeTheme.ink
                        font.pixelSize: 16
                        font.bold: true
                        font.family: HyPrototypeTheme.headingFont
                    }

                    BAct.HyActionConfigForm {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                    }
                }
            }
        }
    }
}
