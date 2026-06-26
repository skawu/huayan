pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: root

    property int currentIndex: 1

    color: HyPrototypeTheme.panelAlt
    border.width: 1
    border.color: HyPrototypeTheme.border

    property list<string> tabLabels: [
        "基本信息", "属性定义", "命令", "报警模板",
        "趋势模板", "默认画面", "通信映射"
    ]

    Row {
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.leftMargin: 8
        spacing: 6

        Repeater {
            model: root.tabLabels

            delegate: Item {
                id: tabItem
                required property string modelData
                required property int index

                width: Math.max(82, tabLabel.implicitWidth + 22)
                height: 26

                Rectangle {
                    anchors.fill: parent
                    radius: 4
                    color: {
                        if (root.currentIndex === tabItem.index) return HyPrototypeTheme.panelSoft
                        if (tabHover.hovered) return HyPrototypeTheme.panel
                        return "transparent"
                    }
                    border.width: root.currentIndex === tabItem.index ? 1 : 0
                    border.color: HyPrototypeTheme.highlight
                }

                HoverHandler { id: tabHover }

                Text {
                    id: tabLabel
                    anchors.centerIn: parent
                    text: tabItem.modelData
                    color: root.currentIndex === tabItem.index ? HyPrototypeTheme.ink : HyPrototypeTheme.muted
                    font.pixelSize: 12
                    font.bold: root.currentIndex === tabItem.index
                    font.family: HyPrototypeTheme.bodyFont
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: root.currentIndex = tabItem.index
                }
            }
        }
    }
}
