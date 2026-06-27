pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../prototype"
import "../prototype/binding-action/components" as BAct

Item {
    id: root

    readonly property color pageBg: HyPrototypeTheme.bgDark

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ═══════════════════════════════════════════════
        // HEADER BAR
        // ═══════════════════════════════════════════════
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 44
            color: HyPrototypeTheme.bgTopbar

            Rectangle {
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
                height: 1
                color: HyPrototypeTheme.border
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                spacing: 12

                // Back arrow
                Text {
                    text: "←"
                    color: HyPrototypeTheme.muted
                    font.pixelSize: 16
                    font.family: HyPrototypeTheme.bodyFont

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        hoverEnabled: true
                        onContainsMouseChanged: {
                            parent.color = containsMouse
                                ? HyPrototypeTheme.ink
                                : HyPrototypeTheme.muted
                        }
                    }
                }

                Text {
                    text: "绑定动作编辑器"
                    color: HyPrototypeTheme.ink
                    font.pixelSize: 16
                    font.bold: true
                    font.family: HyPrototypeTheme.headingFont
                }

                Item { Layout.fillWidth: true }

                // Save button
                Rectangle {
                    implicitWidth: 72
                    implicitHeight: 28
                    radius: HyPrototypeTheme.radiusSm
                    color: HyPrototypeTheme.primaryBlue

                    Text {
                        anchors.centerIn: parent
                        text: "保存"
                        color: "#ffffff"
                        font.pixelSize: 12
                        font.family: HyPrototypeTheme.bodyFont
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                    }
                }
            }
        }

        // ═══════════════════════════════════════════════
        // MAIN CONTENT
        // ═══════════════════════════════════════════════
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // ── LEFT PANEL: Action List ──
            BAct.HyActionListPanel {
                id: actionListPanel
                Layout.preferredWidth: 240
                Layout.minimumWidth: 200
                Layout.fillHeight: true

                onActionSelected: function(idx, name, type) {
                    // Sync with config form
                    configForm.actionType = type
                }
            }

            // ── Divider ──
            Rectangle {
                Layout.fillHeight: true
                implicitWidth: 1
                color: HyPrototypeTheme.border
            }

            // ── RIGHT PANEL: Config + Preview ──
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: pageBg

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0

                    // ── TOP: Configuration Form ──
                    ScrollView {
                        Layout.fillWidth: true
                        Layout.preferredHeight: parent.height * 0.58
                        clip: true
                        ScrollBar.vertical.policy: ScrollBar.AsNeeded

                        BAct.HyActionConfigForm {
                            id: configForm
                            width: parent.width - 32
                            height: Math.max(400, parent.height)
                            anchors.left: parent.left
                            anchors.leftMargin: 16
                            anchors.top: parent.top
                            anchors.topMargin: 16
                        }
                    }

                    // ── Divider ──
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 1
                        color: HyPrototypeTheme.border
                    }

                    // ── BOTTOM: Preview Area ──
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        color: "transparent"

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 16
                            spacing: 8

                            // Preview header
                            Text {
                                text: "动作流预览"
                                color: HyPrototypeTheme.muted
                                font.pixelSize: 12
                                font.bold: true
                                font.family: HyPrototypeTheme.bodyFont
                            }

                            // Preview flow diagram (simplified)
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                radius: HyPrototypeTheme.radiusMd
                                color: HyPrototypeTheme.panel
                                border.width: 1
                                border.color: HyPrototypeTheme.border

                                // Flow diagram: Event → Action → Result
                                RowLayout {
                                    anchors.centerIn: parent
                                    spacing: 0

                                    // Event node
                                    Rectangle {
                                        implicitWidth: 100
                                        implicitHeight: 36
                                        radius: 18  // pill shape
                                        color: HyPrototypeTheme.panelAlt
                                        border.width: 1
                                        border.color: HyPrototypeTheme.info

                                        Text {
                                            anchors.centerIn: parent
                                            text: "单击时"
                                            color: HyPrototypeTheme.info
                                            font.pixelSize: 12
                                            font.family: HyPrototypeTheme.bodyFont
                                        }
                                    }

                                    // Arrow
                                    Text {
                                        text: "→"
                                        color: HyPrototypeTheme.muted
                                        font.pixelSize: 20
                                        font.family: HyPrototypeTheme.bodyFont
                                        leftPadding: 12
                                        rightPadding: 12
                                    }

                                    // Action node
                                    Rectangle {
                                        implicitWidth: 120
                                        implicitHeight: 36
                                        radius: HyPrototypeTheme.radiusSm
                                        color: HyPrototypeTheme.panelAlt
                                        border.width: 1
                                        border.color: HyPrototypeTheme.accent

                                        Text {
                                            anchors.centerIn: parent
                                            text: configForm.actionType
                                            color: HyPrototypeTheme.accent
                                            font.pixelSize: 12
                                            font.family: HyPrototypeTheme.bodyFont
                                        }
                                    }

                                    // Arrow
                                    Text {
                                        text: "→"
                                        color: HyPrototypeTheme.muted
                                        font.pixelSize: 20
                                        font.family: HyPrototypeTheme.bodyFont
                                        leftPadding: 12
                                        rightPadding: 12
                                    }

                                    // Result node
                                    Rectangle {
                                        implicitWidth: 100
                                        implicitHeight: 36
                                        radius: 18  // pill shape
                                        color: HyPrototypeTheme.panelAlt
                                        border.width: 1
                                        border.color: HyPrototypeTheme.success

                                        Text {
                                            anchors.centerIn: parent
                                            text: "执行完成"
                                            color: HyPrototypeTheme.success
                                            font.pixelSize: 12
                                            font.family: HyPrototypeTheme.bodyFont
                                        }
                                    }
                                }

                                // Empty state hint
                                Text {
                                    anchors.bottom: parent.bottom
                                    anchors.right: parent.right
                                    anchors.margins: 12
                                    text: "流程预览: 事件触发 → 动作执行 → 结果反馈"
                                    color: HyPrototypeTheme.muted
                                    font.pixelSize: 11
                                    font.family: HyPrototypeTheme.bodyFont
                                    opacity: 0.6
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
