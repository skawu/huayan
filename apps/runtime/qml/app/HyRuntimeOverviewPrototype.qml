pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../designer/qml/prototype"
import "../prototype/runtime-components"

Rectangle {
    id: root
    color: HyPrototypeTheme.bgDarker

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        HyRuntimeStatusBarPanel {
            id: statusBar
            Layout.fillWidth: true
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            HyRuntimeSideNavPanel {
                id: sideNav
            }

            HyRuntimeScadaCanvas {
                id: scadaCanvas
            }

            HyRuntimeInfoSidePanel {
                id: infoPanel
            }
        }

        // 底部事件日志 —— 可折叠，默认收起
        Item {
            id: bottomPanel
            Layout.fillWidth: true
            Layout.preferredHeight: expanded ? eventLog.implicitHeight + toggleBar.height : toggleBar.height

            property bool expanded: false

            // 展开/收起切换栏
            Rectangle {
                id: toggleBar
                width: parent.width
                height: 28
                color: HyPrototypeTheme.bgTopbar
                border.width: 1
                border.color: HyPrototypeTheme.border

                Text {
                    anchors.centerIn: parent
                    text: bottomPanel.expanded ? "▼ 收起事件日志" : "▲ 展开事件日志"
                    color: HyPrototypeTheme.accent
                    font.pixelSize: 11
                    font.family: HyPrototypeTheme.bodyFont
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: bottomPanel.expanded = !bottomPanel.expanded
                }
            }

            HyRuntimeEventLogPanel {
                id: eventLog
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: toggleBar.bottom
                visible: bottomPanel.expanded
            }
        }
    }
}
