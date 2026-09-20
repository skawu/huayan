pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../../../common/qml/theme" as SharedTokens
Item {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: tabBar

    // ── Theme colors ──
    property color panelColor: tokens.colorBgBase
    property color panelAltColor: tokens.shadowColorBase
    property color borderColor: tokens.pageSurfacePanelRaised
    property color highlightColor: tokens.pageAccentPrimary
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextSecondary
    property string bodyFontFamily: "Segoe UI"

    // ── Model / State ──
    property var pageModel: null          // ListModel with pageName + templateName roles
    property int currentIndex: -1

    // ── Signals ──
    signal switchPageRequested(int index)
    signal addPageRequested()
    signal removePageRequested(int index)
    signal renamePageRequested(int index, string newTitle)
    signal moveLeftRequested(int index)
    signal moveRightRequested(int index)

    // ── Rename state ──
    property int _editingIndex: -1
    property string _editingText: ""

    implicitHeight: 36

    Rectangle {
        anchors.fill: parent
        color: tabBar.panelAltColor
        border.width: 1
        border.color: tabBar.borderColor

        RowLayout {
            anchors.left: parent.left
            anchors.right: addBtn.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            spacing: 0
            clip: true

            Repeater {
                id: tabRepeater
                model: tabBar.pageModel

                delegate: Item {
                    required property int index
                    required property string pageName
                    required property string templateName

                    id: tabDelegate
                    implicitWidth: Math.max(90, tabLabel.implicitWidth + 44)
                    implicitHeight: tabBar.implicitHeight

                    property bool _isEditing: tabBar._editingIndex === index
                    property bool _isCurrent: tabBar.currentIndex === index

                    Rectangle {
                        anchors.fill: parent
                        color: _isCurrent ? tabBar.panelColor : "transparent"
                        border.width: 0

                        Rectangle {
                            anchors.top: parent.top
                            anchors.left: parent.left
                            anchors.right: parent.right
                            height: 2
                            color: _isCurrent ? tabBar.highlightColor : "transparent"
                        }
                    }

                    // Normal label
                    Text {
                        id: tabLabel
                        anchors.left: parent.left
                        anchors.leftMargin: 12
                        anchors.right: closeBtn.left
                        anchors.rightMargin: 4
                        anchors.verticalCenter: parent.verticalCenter
                        text: {
                            if (tabDelegate._isEditing)
                                return ""
                            return pageName
                        }
                        color: _isCurrent ? tabBar.inkColor : tabBar.mutedInkColor
                        font.pixelSize: 11
                        font.family: tabBar.bodyFontFamily
                        elide: Text.ElideRight
                        visible: !tabDelegate._isEditing
                    }

                    // Inline rename TextInput
                    TextInput {
                        anchors.left: parent.left
                        anchors.leftMargin: 12
                        anchors.right: closeBtn.left
                        anchors.rightMargin: 4
                        anchors.verticalCenter: parent.verticalCenter
                        text: tabBar._editingText
                        color: tabBar.inkColor
                        font.pixelSize: 11
                        font.family: tabBar.bodyFontFamily
                        visible: tabDelegate._isEditing
                        selectByMouse: true
                        focus: tabDelegate._isEditing

                        onEditingFinished: {
                            var newName = text.trim()
                            if (newName.length > 0 && newName !== pageName) {
                                tabBar.renamePageRequested(index, newName)
                            }
                            tabBar._editingIndex = -1
                            tabBar._editingText = ""
                        }

                        Keys.onEscapePressed: {
                            tabBar._editingIndex = -1
                            tabBar._editingText = ""
                        }
                    }

                    // Close button
                    Rectangle {
                        id: closeBtn
                        anchors.right: parent.right
                        anchors.rightMargin: 4
                        anchors.verticalCenter: parent.verticalCenter
                        width: 18
                        height: 18
                        radius: 9

                        color: {
                            if (closeBtn.containsMouse) {
                                return tabBar._isCurrent ? tokens.colorDanger : Qt.lighter(tabBar.panelAltColor, 1.5)
                            }
                            return "transparent"
                        }

                        Text {
                            anchors.centerIn: parent
                            text: "×"
                            color: tabBar.mutedInkColor
                            font.pixelSize: 12
                            font.bold: true
                        }

                        MouseArea {
                            id: closeBtnArea
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: {
                                tabBar.removePageRequested(index)
                            }
                            property bool containsMouse: containsMouse || closeBtnArea.containsMouse
                        }
                    }

                    // Context menu for page reorder
                    Menu {
                        id: pageContextMenu

                        MenuItem {
                            text: "左移"
                            enabled: index > 0
                            onClicked: tabBar.moveLeftRequested(index)
                        }
                        MenuItem {
                            text: "右移"
                            enabled: index < tabRepeater.count - 1
                            onClicked: tabBar.moveRightRequested(index)
                        }
                    }

                    // Main click + double-click region
                    MouseArea {
                        anchors.fill: parent
                        anchors.rightMargin: 18
                        acceptedButtons: Qt.LeftButton | Qt.RightButton
                        hoverEnabled: false

                        onClicked: (mouse) => {
                            if (mouse.button === Qt.RightButton) {
                                pageContextMenu.popup()
                                return
                            }
                            if (tabBar._editingIndex >= 0) {
                                // Finalize any ongoing rename
                                tabBar._editingIndex = -1
                                tabBar._editingText = ""
                            }
                            if (tabBar.currentIndex !== index) {
                                tabBar.switchPageRequested(index)
                            }
                        }

                        onDoubleClicked: {
                            tabBar._editingIndex = index
                            tabBar._editingText = tabLabel.text
                            // Focus the TextInput after it becomes visible
                            Qt.callLater(function() {
                                var inp = tabDelegate;  // will find child
                            })
                        }
                    }

                    // Separator line between tabs
                    Rectangle {
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.topMargin: 6
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: 6
                        width: 1
                        color: tabBar.borderColor
                        visible: index < tabRepeater.count - 1
                    }
                }
            }

            Item { Layout.fillWidth: true }
        }

        // "+" Add page button
        Rectangle {
            id: addBtn
            anchors.right: parent.right
            anchors.rightMargin: 2
            anchors.verticalCenter: parent.verticalCenter
            width: 30
            height: Math.round(parent.height * 0.7)
            radius: 8
            color: addBtnArea.containsMouse ? Qt.lighter(tabBar.panelAltColor, 1.2) : "transparent"

            Text {
                anchors.centerIn: parent
                text: "+"
                color: tabBar.mutedInkColor
                font.pixelSize: 16
                font.bold: true
                font.family: tabBar.bodyFontFamily
            }

            MouseArea {
                id: addBtnArea
                anchors.fill: parent
                hoverEnabled: true
                onClicked: tabBar.addPageRequested()
            }
        }
    }
}
