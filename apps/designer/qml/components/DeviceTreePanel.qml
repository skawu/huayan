pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQml.Models

/// @brief 设备模型树面板
///
/// 展示 Device → Resource → FBNetwork → FunctionBlock 三级树结构。
/// 选中树节点后通过信号通知外部（设备树浏览时导航，选中 FB 时在属性面板显示）。
import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: root

    // ── Properties ──
    property var controller: null
    property color panelColor: tokens.colorBgBase
    property color panelAltColor: tokens.pageSurfaceDeep
    property color borderColor: tokens.pageSurfacePanelRaised
    property color accentColor: tokens.pageAccentStrong
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextSecondary
    property color highlightColor: tokens.colorAccent
    property string headingFontFamily: "Segoe UI"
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
                id: addResourceButton
                text: "＋ 资源"
                flat: true
                font.pixelSize: 11
                font.family: root.bodyFontFamily
                implicitHeight: 28
                background: Rectangle {
                    color: addResourceButton.hovered ? Qt.darker(root.panelAltColor, 1.1) : root.panelAltColor
                    radius: 6
                    border.width: 1
                    border.color: root.borderColor
                }
                contentItem: Text {
                    text: addResourceButton.text
                    color: root.accentColor
                    font: addResourceButton.font
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: {
                    if (root.controller && root.controller.hasDevice) {
                        root.controller.addResource("Resource_" + Math.floor(Math.random() * 1000))
                    }
                }
            }

            Button {
                id: deleteButton
                text: "✕ 删除"
                flat: true
                font.pixelSize: 11
                font.family: root.bodyFontFamily
                implicitHeight: 28
                background: Rectangle {
                    color: deleteButton.hovered ? Qt.darker(root.panelAltColor, 1.1) : root.panelAltColor
                    radius: 6
                    border.width: 1
                    border.color: root.borderColor
                }
                contentItem: Text {
                    text: deleteButton.text
                    color: tokens.pageDangerSoft
                    font: deleteButton.font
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
                selectionMode: TableView.SingleSelection

                // Single column layout
                property var columnWidth: treeView.width - 4

                delegate: Rectangle {
                    id: treeDelegate
                    implicitHeight: 32
                    width: parent ? parent.width : treeView.columnWidth
                    color: current ? Qt.darker(root.accentColor, 0.2) : "transparent"
                    radius: 4

                    required property int row
                    required property int column
                    required property int depth
                    required property bool current
                    required property var model

                    Text {
                        x: 12 + treeDelegate.depth * 16
                        anchors.verticalCenter: parent.verticalCenter
                        text: treeDelegate.model ? treeDelegate.model.display : ""
                        color: root.inkColor
                        font.pixelSize: 12
                        font.family: root.bodyFontFamily
                        elide: Text.ElideRight
                        width: parent.width - x - 8
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            var modelIndex = treeView.index(treeDelegate.row, treeDelegate.column)
                            if (treeView.selectionModel) {
                                treeView.selectionModel.setCurrentIndex(
                                    modelIndex,
                                    ItemSelectionModel.ClearAndSelect
                                )
                            }
                            if (root.controller) {
                                root.controller.onTreeSelectionChanged(
                                    modelIndex,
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
