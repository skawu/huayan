pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import "../../../../designer/qml/prototype"

Rectangle {
    id: root

    property int currentIndex: 0

    Layout.preferredWidth: 210
    Layout.fillHeight: true
    color: HyPrototypeTheme.bgNav
    border.width: 1
    border.color: HyPrototypeTheme.border

    property list<var> navModel: [
        { text: "总览监控" },
        { text: "区域监控" },
        { text: "设备列表" },
        { text: "报警中心" },
        { text: "趋势中心" },
        { text: "视频联动" }
    ]

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyPrototypeTheme.marginPage
        spacing: HyPrototypeTheme.spacingSm

        Repeater {
            model: root.navModel

            delegate: NavItem {
                id: navigationItem
                required property var modelData
                required property int index

                text: modelData.text
                active: index === root.currentIndex

                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.currentIndex = index
                    onEntered: if (index !== root.currentIndex) navigationItem.itemHovered = true
                    onExited: navigationItem.itemHovered = false
                }
            }
        }

        Item { Layout.fillHeight: true }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 92
            radius: HyPrototypeTheme.radiusMd
            color: HyPrototypeTheme.panelAlt
            border.width: 1
            border.color: HyPrototypeTheme.border

            Text {
                anchors.fill: parent
                anchors.margins: HyPrototypeTheme.marginPage
                text: "运行摘要\n设备在线：36/38\n通信链路：4\n当前班次：早班"
                color: HyPrototypeTheme.muted
                font.pixelSize: 12
                font.family: HyPrototypeTheme.bodyFont
                wrapMode: Text.WordWrap
            }
        }
    }

    component NavItem: Rectangle {
        property string text: ""
        property bool active: false
        property bool itemHovered: false

        Layout.fillWidth: true
        implicitHeight: 42
        radius: HyPrototypeTheme.radiusSm
        color: active ? HyPrototypeTheme.rowActive
                      : itemHovered ? HyPrototypeTheme.panelSoft : "transparent"
        border.width: active ? 1 : 0
        border.color: HyPrototypeTheme.highlight

        Behavior on color { ColorAnimation { duration: 120 } }

        // 左侧选中指示条
        Rectangle {
            visible: parent.active
            anchors {
                left: parent.left
                top: parent.top
                bottom: parent.bottom
            }
            width: 3
            color: HyPrototypeTheme.accent
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            x: HyPrototypeTheme.spacingLg
            text: parent.text
            color: active ? HyPrototypeTheme.ink : HyPrototypeTheme.muted
            font.pixelSize: 14
            font.bold: active
            font.family: HyPrototypeTheme.bodyFont
        }
    }
}
