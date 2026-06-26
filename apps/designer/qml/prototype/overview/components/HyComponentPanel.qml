pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: root
    color: HyPrototypeTheme.bgDark
    width: 260

    ColumnLayout {
        anchors.fill: parent
        spacing: 2

        Label {
            Layout.fillWidth: true
            Layout.leftMargin: 8
            Layout.topMargin: 4
            text: "\u7ec4\u4ef6\u5e93"
            color: HyPrototypeTheme.ink
            font.pixelSize: 14
            font.bold: true
            font.family: HyPrototypeTheme.bodyFont
        }

        Item { Layout.preferredHeight: 4 }

        Rectangle {
            Layout.fillWidth: true
            Layout.leftMargin: 8
            Layout.rightMargin: 8
            implicitHeight: 28
            radius: 4
            color: HyPrototypeTheme.panelAlt
            Label {
                anchors { verticalCenter: parent.verticalCenter; left: parent.left; leftMargin: 8 }
                text: "\u641c\u7d22\u7ec4\u4ef6..."
                color: HyPrototypeTheme.muted
                font.pixelSize: 12
                font.family: HyPrototypeTheme.bodyFont
            }
        }

        Item { Layout.preferredHeight: 6 }

        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            ScrollBar.vertical.policy: ScrollBar.AsNeeded

            ColumnLayout {
                width: parent.width
                spacing: 6

                ComponentSection {
                    title: "\u663e\u793a\u7ec4\u4ef6"
                    collapsed: false
                    items: [
                        { label: "Text label", icon: "T" },
                        { label: "Image box", icon: "\u25a1" },
                        { label: "Rectangle", icon: "\u25ad" },
                        { label: "Circle shape", icon: "\u25cb" }
                    ]
                }

                ComponentSection {
                    title: "\u63a7\u5236\u7ec4\u4ef6"
                    collapsed: false
                    items: [
                        { label: "Button", icon: "\u25b6" },
                        { label: "Toggle switch", icon: "\u21c4" },
                        { label: "Slider", icon: "\u2014" },
                        { label: "Dropdown", icon: "\u2328" }
                    ]
                }

                ComponentSection {
                    title: "\u5de5\u827a\u7ec4\u4ef6"
                    collapsed: false
                    items: [
                        { label: "Tank icon", icon: "\u229f" },
                        { label: "Valve icon", icon: "\u229e" },
                        { label: "Pump icon", icon: "\u2299" },
                        { label: "Pipe icon", icon: "\u2550" }
                    ]
                }

                ComponentSection {
                    title: "\u76d1\u63a7\u7ec4\u4ef6"
                    collapsed: false
                    items: [
                        { label: "KPI card", icon: "\u25a3" },
                        { label: "Trend chart", icon: "\u2248" },
                        { label: "Alarm badge", icon: "\u26a0" }
                    ]
                }
            }
        }
    }

    component ComponentSection: ColumnLayout {
        property string title: ""
        property bool collapsed: false
        property var items: []

        spacing: 2

        Rectangle {
            Layout.fillWidth: true
            Layout.leftMargin: 8
            Layout.rightMargin: 8
            implicitHeight: 26
            radius: 4
            color: HyPrototypeTheme.panelAlt

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                spacing: 6

                Label {
                    text: collapsed ? "\u25b6" : "\u25bc"
                    color: HyPrototypeTheme.muted
                    font.pixelSize: 9
                }

                Label {
                    text: title
                    color: HyPrototypeTheme.muted
                    font.pixelSize: 11
                    font.bold: true
                    font.family: HyPrototypeTheme.bodyFont
                }

                Item { Layout.fillWidth: true }

                Label {
                    text: items.length
                    color: HyPrototypeTheme.muted
                    font.pixelSize: 10
                    font.family: HyPrototypeTheme.bodyFont
                }
            }

            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: collapsed = !collapsed
            }
        }

        Flow {
            Layout.fillWidth: true
            Layout.leftMargin: 12
            Layout.rightMargin: 8
            spacing: 4
            visible: !collapsed

            Repeater {
                model: items

                delegate: Rectangle {
                    required property var modelData

                    width: (parent.width - 4) / 2
                    height: 32
                    radius: 4
                    color: HyPrototypeTheme.panel
                    border { width: 1; color: HyPrototypeTheme.border }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        anchors.rightMargin: 8
                        spacing: 6

                        Label {
                            text: modelData.icon
                            color: HyPrototypeTheme.accent
                            font.pixelSize: 12
                            font.family: HyPrototypeTheme.bodyFont
                        }

                        Label {
                            text: modelData.label
                            color: HyPrototypeTheme.ink
                            font.pixelSize: 11
                            font.family: HyPrototypeTheme.bodyFont
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        property bool hovered: false
                        onEntered: hovered = true
                        onExited: hovered = false

                        Rectangle {
                            anchors.fill: parent
                            radius: 4
                            color: HyPrototypeTheme.highlight
                            opacity: parent.hovered ? 0.12 : 0
                        }
                    }
                }
            }
        }
    }
}
