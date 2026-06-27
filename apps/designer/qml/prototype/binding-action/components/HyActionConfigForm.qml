pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../.."

Rectangle {
    id: root
    color: "transparent"

    property string actionName: "导航到仪表盘"
    property string triggerEvent: "单击时"
    property string actionType: "导航"

    signal actionTypeChanged(string newType)

    // Action types that have "目标页面" parameter
    property bool hasTargetPage: actionType === "导航" || actionType === "弹窗"
    // Action types that have "数据源/变量" parameter
    property bool hasDataSource: actionType === "数据请求" || actionType === "赋值"

    // Event type list - matching HyEventListPanel
    readonly property var eventTypes: [
        "加载时", "单击时", "双击时", "值变化时",
        "鼠标移入时", "鼠标移出时", "报警触发时", "定时触发时"
    ]

    // Action type list
    readonly property var actionTypes: [
        "导航", "数据请求", "赋值", "弹窗", "关闭窗口"
    ]

    Component.onCompleted: {
        eventCombo.currentIndex = eventTypes.indexOf(triggerEvent)
        if (eventCombo.currentIndex < 0) eventCombo.currentIndex = 1
        actionCombo.currentIndex = actionTypes.indexOf(actionType)
        if (actionCombo.currentIndex < 0) actionCombo.currentIndex = 0
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        // ── Section: 动作名称 ──
        Text {
            text: "动作名称"
            color: HyPrototypeTheme.muted
            font.pixelSize: 12
            font.bold: true
            font.family: HyPrototypeTheme.bodyFont
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 36
            radius: 4
            color: HyPrototypeTheme.panelAlt
            border.width: 1
            border.color: HyPrototypeTheme.border

            TextInput {
                id: nameField
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                verticalAlignment: TextInput.AlignVCenter
                text: root.actionName
                color: HyPrototypeTheme.ink
                font.pixelSize: 13
                font.family: HyPrototypeTheme.bodyFont
                selectByMouse: true

                onTextChanged: root.actionName = text
            }
        }

        // ── Section: 触发事件 ──
        Text {
            text: "触发事件"
            color: HyPrototypeTheme.muted
            font.pixelSize: 12
            font.bold: true
            font.family: HyPrototypeTheme.bodyFont
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 36
            radius: 4
            color: HyPrototypeTheme.panelAlt
            border.width: 1
            border.color: HyPrototypeTheme.border

            ComboBox {
                id: eventCombo
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                model: root.eventTypes

                background: Item {}
                contentItem: Text {
                    anchors.fill: parent
                    verticalAlignment: Text.AlignVCenter
                    text: eventCombo.currentText
                    color: HyPrototypeTheme.ink
                    font.pixelSize: 13
                    font.family: HyPrototypeTheme.bodyFont
                }

                indicator: Text {
                    anchors.right: parent.right
                    anchors.rightMargin: 4
                    anchors.verticalCenter: parent.verticalCenter
                    text: "▼"
                    color: HyPrototypeTheme.muted
                    font.pixelSize: 10
                }

                onCurrentTextChanged: {
                    if (currentText) root.triggerEvent = currentText
                }

                delegate: ItemDelegate {
                    width: eventCombo.width
                    implicitHeight: 32
                    contentItem: Text {
                        text: modelData
                        color: HyPrototypeTheme.ink
                        font.pixelSize: 13
                        font.family: HyPrototypeTheme.bodyFont
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        color: highlighted ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.bgDark
                    }
                }

                popup: Popup {
                    y: eventCombo.height
                    width: eventCombo.width
                    implicitHeight: contentItem.implicitHeight
                    padding: 2

                    contentItem: ListView {
                        clip: true
                        implicitHeight: contentHeight
                        model: eventCombo.popup.visible ? eventCombo.delegateModel : null
                        currentIndex: eventCombo.highlightedIndex
                    }

                    background: Rectangle {
                        color: HyPrototypeTheme.bgDark
                        border.width: 1
                        border.color: HyPrototypeTheme.border
                        radius: 4
                    }
                }
            }
        }

        // ── Section: 动作类型 ──
        Text {
            text: "动作类型"
            color: HyPrototypeTheme.muted
            font.pixelSize: 12
            font.bold: true
            font.family: HyPrototypeTheme.bodyFont
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 36
            radius: 4
            color: HyPrototypeTheme.panelAlt
            border.width: 1
            border.color: HyPrototypeTheme.border

            ComboBox {
                id: actionCombo
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                model: root.actionTypes

                background: Item {}
                contentItem: Text {
                    anchors.fill: parent
                    verticalAlignment: Text.AlignVCenter
                    text: actionCombo.currentText
                    color: HyPrototypeTheme.ink
                    font.pixelSize: 13
                    font.family: HyPrototypeTheme.bodyFont
                }

                indicator: Text {
                    anchors.right: parent.right
                    anchors.rightMargin: 4
                    anchors.verticalCenter: parent.verticalCenter
                    text: "▼"
                    color: HyPrototypeTheme.muted
                    font.pixelSize: 10
                }

                onCurrentTextChanged: {
                    if (currentText) {
                        root.actionType = currentText
                        root.actionTypeChanged(currentText)
                    }
                }

                delegate: ItemDelegate {
                    width: actionCombo.width
                    implicitHeight: 32
                    contentItem: Text {
                        text: modelData
                        color: HyPrototypeTheme.ink
                        font.pixelSize: 13
                        font.family: HyPrototypeTheme.bodyFont
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        color: highlighted ? HyPrototypeTheme.primaryBlue : HyPrototypeTheme.bgDark
                    }
                }

                popup: Popup {
                    y: actionCombo.height
                    width: actionCombo.width
                    implicitHeight: contentItem.implicitHeight
                    padding: 2

                    contentItem: ListView {
                        clip: true
                        implicitHeight: contentHeight
                        model: actionCombo.popup.visible ? actionCombo.delegateModel : null
                        currentIndex: actionCombo.highlightedIndex
                    }

                    background: Rectangle {
                        color: HyPrototypeTheme.bgDark
                        border.width: 1
                        border.color: HyPrototypeTheme.border
                        radius: 4
                    }
                }
            }
        }

        // ── Section: 参数配置 ──
        Text {
            text: "参数配置"
            color: HyPrototypeTheme.muted
            font.pixelSize: 12
            font.bold: true
            font.family: HyPrototypeTheme.bodyFont
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 4
            color: HyPrototypeTheme.panelAlt
            border.width: 1
            border.color: HyPrototypeTheme.border

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 12

                // ── Target page (for "导航" or "弹窗") ──
                Text {
                    text: "目标页面"
                    color: HyPrototypeTheme.muted
                    font.pixelSize: 12
                    font.family: HyPrototypeTheme.bodyFont
                    visible: root.hasTargetPage
                }
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 32
                    radius: 4
                    color: HyPrototypeTheme.tableHeader
                    border.width: 1
                    border.color: HyPrototypeTheme.border
                    visible: root.hasTargetPage

                    TextInput {
                        anchors {
                            verticalCenter: parent.verticalCenter
                            left: parent.left
                            leftMargin: 10
                            right: parent.right
                            rightMargin: 10
                        }
                        text: "/home/dashboard"
                        color: HyPrototypeTheme.ink
                        font.pixelSize: 12
                        font.family: HyPrototypeTheme.bodyFont
                        selectByMouse: true
                        verticalAlignment: TextInput.AlignVCenter
                    }
                }

                // ── Data source (for "数据请求" or "赋值") ──
                Text {
                    text: "数据源/Tag"
                    color: HyPrototypeTheme.muted
                    font.pixelSize: 12
                    font.family: HyPrototypeTheme.bodyFont
                    visible: root.hasDataSource
                }
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 32
                    radius: 4
                    color: HyPrototypeTheme.tableHeader
                    border.width: 1
                    border.color: HyPrototypeTheme.border
                    visible: root.hasDataSource

                    TextInput {
                        anchors {
                            verticalCenter: parent.verticalCenter
                            left: parent.left
                            leftMargin: 10
                            right: parent.right
                            rightMargin: 10
                        }
                        text: "tag.device1.temperature"
                        color: HyPrototypeTheme.ink
                        font.pixelSize: 12
                        font.family: HyPrototypeTheme.bodyFont
                        selectByMouse: true
                        verticalAlignment: TextInput.AlignVCenter
                    }
                }

                // ── Parameter name ──
                Text {
                    text: "参数名称"
                    color: HyPrototypeTheme.muted
                    font.pixelSize: 12
                    font.family: HyPrototypeTheme.bodyFont
                }
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 32
                    radius: 4
                    color: HyPrototypeTheme.tableHeader
                    border.width: 1
                    border.color: HyPrototypeTheme.border

                    TextInput {
                        anchors {
                            verticalCenter: parent.verticalCenter
                            left: parent.left
                            leftMargin: 10
                            right: parent.right
                            rightMargin: 10
                        }
                        text: root.hasTargetPage ? "pageId" : "tagPath"
                        color: HyPrototypeTheme.ink
                        font.pixelSize: 12
                        font.family: HyPrototypeTheme.bodyFont
                        selectByMouse: true
                        verticalAlignment: TextInput.AlignVCenter
                    }
                }

                // ── Parameter value ──
                Text {
                    text: "参数值"
                    color: HyPrototypeTheme.muted
                    font.pixelSize: 12
                    font.family: HyPrototypeTheme.bodyFont
                }
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 32
                    radius: 4
                    color: HyPrototypeTheme.tableHeader
                    border.width: 1
                    border.color: HyPrototypeTheme.border

                    TextInput {
                        anchors {
                            verticalCenter: parent.verticalCenter
                            left: parent.left
                            leftMargin: 10
                            right: parent.right
                            rightMargin: 10
                        }
                        color: HyPrototypeTheme.ink
                        font.pixelSize: 12
                        font.family: HyPrototypeTheme.bodyFont
                        selectByMouse: true
                        verticalAlignment: TextInput.AlignVCenter
                    }
                }
            }
        }
    }
}
