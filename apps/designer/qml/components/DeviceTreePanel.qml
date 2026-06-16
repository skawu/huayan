pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/// @brief 设备模型树面板
///
/// 展示 Device → Resource → FBNetwork → FunctionBlock 三级树结构。
/// 选中树节点后通过信号通知外部（设备树浏览时导航，选中 FB 时在属性面板显示）。
Rectangle {
    id: root

    // ── Properties ──
    property var controller: null
    property color panelColor: "#101a26"
    property color panelAltColor: "#0d1621"
    property color borderColor: "#23425f"
    property color accentColor: "#20c997"
    property color inkColor: "#e6f0fb"
    property color mutedInkColor: "#8da5bf"
    property color highlightColor: "#2f9cff"
    property string headingFontFamily: "Bahnschrift"
    property string bodyFontFamily: "Segoe UI"

    // ── Signals ──
    signal addNewResourceRequested()
    signal removeSelectedRequested()

    color: panelColor
    border.width: 1
    border.color: borderColor
    radius: 8

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8

        // Toolbar
        RowLayout {
            Layout.fillWidth: true
            spacing: 4

            Button {
                text: "＋ 资源"
                flat: true
                font.pixelSize: 11
                font.family: root.bodyFontFamily
                implicitHeight: 28
                background: Rectangle {
                    color: parent.hovered ? Qt.darker(root.panelAltColor, 1.1) : root.panelAltColor
                    radius: 6
                    border.width: 1
                    border.color: root.borderColor
                }
                contentItem: Text {
                    text: parent.text
                    color: root.accentColor
                    font: parent.font
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: {
                    if (root.controller && root.controller.hasDevice) {
                        root.controller.addResource("Resource_" + Math.floor(Math.random() * 1000))
                    }
                }
            }

            Button {
                text: "✕ 删除"
                flat: true
                font.pixelSize: 11
                font.family: root.bodyFontFamily
                implicitHeight: 28
                background: Rectangle {
                    color: parent.hovered ? Qt.darker(root.panelAltColor, 1.1) : root.panelAltColor
                    radius: 6
                    border.width: 1
                    border.color: root.borderColor
                }
                contentItem: Text {
                    text: parent.text
                    color: "#f06565"
                    font: parent.font
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: {
                    if (root.controller) {
                        root.controller.removeSelectedNode()
                    }
                }
            }

            Item { Layout.fillWidth: true }
        }

        // TreeView
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "transparent"
            border.width: 1
            border.color: root.borderColor
            radius: 6
            clip: true

            TreeView {
                id: treeView
                anchors.fill: parent
                anchors.margins: 1
                model: root.controller ? root.controller.treeModel : null
                selectionMode: TreeView.SelectionSingle

                // Single column layout
                property var columnWidth: treeView.width - 4

                delegate: Rectangle {
                    id: treeDelegate
                    implicitHeight: 32
                    width: parent ? parent.width : treeView.columnWidth
                    color: {
                        var selected = treeView.currentIndex
                        if (selected && selected.row === row) {
                            if (selected.parent === parent)  // compare QModelIndex
                                return Qt.darker(root.accentColor, 0.2)
                        }
                        return "transparent"
                    }
                    radius: 4

                    required property int row
                    required property var model
                    required property var parent

                    Text {
                        x: (model ? (model.row === 0 ? 12 : 24) : 12)
                        anchors.verticalCenter: parent.verticalCenter
                        text: model ? model.display : ""
                        color: root.inkColor
                        font.pixelSize: 12
                        font.family: root.bodyFontFamily
                        elide: Text.ElideRight
                        width: parent.width - x - 8
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            treeView.currentIndex = treeView.index(row, 0, parent.parent)
                            if (root.controller) {
                                root.controller.onTreeSelectionChanged(
                                    treeView.currentIndex,
                                    treeView.selectionModel ? treeView.selectionModel.currentIndex : null
                                )
                            }
                        }
                    }
                }

                // Override row delegate to handle indentation
                Component {
                    id: treeDelegateComponent
                    Rectangle {
                        implicitHeight: 32
                        color: "transparent"
                    }
                }

                // Use ScrollBar
                ScrollBar.vertical: ScrollBar {
                    active: true
                    policy: ScrollBar.AsNeeded
                }
            }
        }
    }
}
