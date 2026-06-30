import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Non-recursive tree node: renders itself and its immediate children as flat items.
// Grandchildren are NOT expandable (leaf only) to avoid self-referencing issues.
ColumnLayout {
    id: root
    property var node: ({ title: "", leaf: false, expanded: false, active: false, children: [] })
    property string title: node.title || ""
    property bool leaf: node.leaf || false
    property bool expanded: node.expanded || false
    property bool active: node.active || false
    property var children: node.children || []

    spacing: 2

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 26
        radius: 4
        color: active ? "#153a54" : "transparent"

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            spacing: 6

            Label {
                text: leaf ? "" : (expanded ? "\u25BC" : "\u25B6")
                color: "#8da5bf"
                font.pixelSize: 9
                visible: !leaf
                Layout.preferredWidth: 12
            }

            Label {
                text: title
                color: active ? "#e6f0fb" : "#8da5bf"
                font.pixelSize: 12
                font.bold: active
                Layout.fillWidth: true
            }
        }

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: { if (!leaf) expanded = !expanded }
        }
    }

    // NON-RECURSIVE: render children as flat items only
    ColumnLayout {
        Layout.fillWidth: true
        Layout.leftMargin: 18
        spacing: 2
        visible: expanded && children.length > 0

        Repeater {
            model: children
            delegate: Rectangle {
                property var modelData: model.modelData
                Layout.fillWidth: true
                implicitHeight: 26
                radius: 4
                color: modelData.active ? "#153a54" : "transparent"

                Label {
                    anchors { left: parent.left; leftMargin: 8; verticalCenter: parent.verticalCenter }
                    text: modelData.title || ""
                    color: modelData.active ? "#e6f0fb" : "#8da5bf"
                    font.pixelSize: 12
                    font.bold: modelData.active || false
                }
            }
        }
    }
}
