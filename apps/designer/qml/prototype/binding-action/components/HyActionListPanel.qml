pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: root
    color: HyPrototypeTheme.panel
    border.width: 0

    // Signal when an action is selected
    signal actionSelected(int index, string actionName, string actionType)

    // Expose the internal list model for external read/write
    property ListModel actionModel: _actionModel

    // Currently selected index
    property int currentIndex: -1

    // ── Internal model ──
    ListModel {
        id: _actionModel
        ListElement { name: "导航到仪表盘"; type: "导航" }
        ListElement { name: "获取设备数据"; type: "数据请求" }
        ListElement { name: "设置阀门状态"; type: "赋值" }
    }

    function typeIcon(type) {
        switch (type) {
            case "导航": return "↗"
            case "数据请求": return "⇅"
            case "赋值": return "="
            case "弹窗": return "□"
            case "关闭窗口": return "✕"
            default: return "?"
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ── Header ──
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 44
            color: "transparent"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 12

                Text {
                    text: "绑定动作"
                    color: HyPrototypeTheme.ink
                    font.pixelSize: 15
                    font.bold: true
                    font.family: HyPrototypeTheme.bodyFont
                }

                Item { Layout.fillWidth: true }

                // Action count badge
                Rectangle {
                    implicitWidth: 24
                    implicitHeight: 20
                    radius: 10
                    color: HyPrototypeTheme.panelAlt

                    Text {
                        anchors.centerIn: parent
                        text: _actionModel.count
                        color: HyPrototypeTheme.muted
                        font.pixelSize: 11
                        font.family: HyPrototypeTheme.bodyFont
                    }
                }
            }
        }

        // ── Divider ──
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: HyPrototypeTheme.border
        }

        // ── Action list ──
        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            ScrollBar.vertical.policy: ScrollBar.AsNeeded

            ColumnLayout {
                width: root.width
                spacing: 1

                Repeater {
                    model: _actionModel
                    delegate: Rectangle {
                        required property int index
                        required property string name
                        required property string type

                        Layout.fillWidth: true
                        implicitHeight: 36
                        color: index === root.currentIndex
                               ? HyPrototypeTheme.primaryBlue
                               : "transparent"

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 8
                            spacing: 8

                            // Type icon
                            Rectangle {
                                implicitWidth: 22
                                implicitHeight: 22
                                radius: 4
                                color: index === root.currentIndex
                                       ? "#ffffff20"
                                       : HyPrototypeTheme.panelAlt

                                Text {
                                    anchors.centerIn: parent
                                    text: root.typeIcon(type)
                                    color: index === root.currentIndex
                                           ? HyPrototypeTheme.bgLight
                                           : HyPrototypeTheme.accent
                                    font.pixelSize: 11
                                    font.family: HyPrototypeTheme.bodyFont
                                }
                            }

                            Text {
                                text: name
                                color: index === root.currentIndex
                                       ? HyPrototypeTheme.bgLight
                                       : HyPrototypeTheme.ink
                                font.pixelSize: 13
                                font.family: HyPrototypeTheme.bodyFont
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                root.currentIndex = index
                                root.actionSelected(index, name, type)
                            }
                        }
                    }
                }
            }
        }

        // ── Bottom: Add Action button ──
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: HyPrototypeTheme.border
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 44
            color: "transparent"

            RowLayout {
                anchors.centerIn: parent
                spacing: 6

                Text {
                    text: "+"
                    color: HyPrototypeTheme.accent
                    font.pixelSize: 18
                    font.family: HyPrototypeTheme.bodyFont
                }

                Text {
                    text: "添加动作"
                    color: HyPrototypeTheme.accent
                    font.pixelSize: 13
                    font.family: HyPrototypeTheme.bodyFont
                }
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                hoverEnabled: true

                Rectangle {
                    anchors.fill: parent
                    color: HyPrototypeTheme.accent
                    opacity: parent.containsMouse ? 0.08 : 0.0
                }

                onClicked: {
                    _actionModel.append({
                        name: "新动作 " + (_actionModel.count + 1),
                        type: "导航"
                    })
                    root.currentIndex = _actionModel.count - 1
                    root.actionSelected(
                        _actionModel.count - 1,
                        "新动作 " + _actionModel.count,
                        "导航"
                    )
                }
            }
        }
    }
}
