pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../../../common/qml/theme" as SharedTokens
Popup {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: dialog

    property color panelColor: tokens.colorBgBase
    property color panelAltColor: tokens.shadowColorBase
    property color borderColor: tokens.pageSurfacePanelRaised
    property color highlightColor: tokens.pageAccentPrimary
    property color accentColor: tokens.pageAccentStrong
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextSecondary
    property string headingFontFamily: "Segoe UI"
    property string bodyFontFamily: "Segoe UI"

    property string deviceName: ""
    property string deviceType: ""

    signal confirmed(string name, string type)
    signal cancelled()

    modal: true
    dim: true
    x: Math.round((parent.width - width) / 2)
    y: Math.round((parent.height - height) / 2)
    width: 400
    height: 320
    padding: 0

    background: Rectangle {
        radius: 16
        color: dialog.panelColor
        border.width: 1
        border.color: dialog.borderColor
    }

    contentItem: ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ── Header ──
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 52
            radius: 16
            color: dialog.panelAltColor

            Label {
                anchors.left: parent.left
                anchors.leftMargin: 20
                anchors.verticalCenter: parent.verticalCenter
                text: "新建设备"
                color: dialog.inkColor
                font.pixelSize: 16
                font.bold: true
                font.family: dialog.headingFontFamily
            }
        }

        // ── Form body ──
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16
            anchors.margins: 20
            anchors.topMargin: 16

            // Device Name
            Label {
                text: "设备名称"
                color: dialog.mutedInkColor
                font.pixelSize: 11
                font.family: dialog.bodyFontFamily
            }
            TextField {
                id: nameField
                Layout.fillWidth: true
                placeholderText: "请输入设备名称"
                placeholderTextColor: Qt.lighter(dialog.mutedInkColor, 1.3)
                color: dialog.inkColor
                selectedTextColor: tokens.pageSurfaceDeep
                selectionColor: dialog.highlightColor
                background: Rectangle {
                    radius: 10
                    color: dialog.panelColor
                    border.width: 1
                    border.color: dialog.borderColor
                }
                onAccepted: typeCombo.forceActiveFocus()
                Component.onCompleted: forceActiveFocus()
            }

            // Device Type
            Label {
                text: "设备类型"
                color: dialog.mutedInkColor
                font.pixelSize: 11
                font.family: dialog.bodyFontFamily
            }
            ComboBox {
                id: typeCombo
                Layout.fillWidth: true
                model: ["HuaYan PLC", "Modbus Gateway", "Generic Device"]
                currentIndex: 0

                font.pixelSize: 12
                font.family: dialog.bodyFontFamily

                background: Rectangle {
                    radius: 10
                    color: dialog.panelColor
                    border.width: 1
                    border.color: dialog.borderColor
                }

                contentItem: Text {
                    text: typeCombo.displayText
                    color: dialog.inkColor
                    font: typeCombo.font
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 12
                }

                indicator: Text {
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    text: "▼"
                    color: dialog.mutedInkColor
                    font.pixelSize: 10
                }

                delegate: ItemDelegate {
                    implicitHeight: 34
                    width: typeCombo.width

                    contentItem: Text {
                        text: modelData
                        color: typeCombo.currentIndex === index ? dialog.inkColor : dialog.mutedInkColor
                        font.pixelSize: 12
                        font.family: dialog.bodyFontFamily
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 12
                    }

                    background: Rectangle {
                        color: typeCombo.highlightedIndex === index
                            ? Qt.rgba(0.18, 0.48, 0.85, 0.25)
                            : "transparent"
                    }
                }

                popup: Popup {
                    y: typeCombo.height + 4
                    width: typeCombo.width
                    implicitHeight: contentItem.implicitHeight + 4

                    contentItem: ListView {
                        clip: true
                        implicitHeight: contentHeight + 4
                        model: typeCombo.delegateModel
                        currentIndex: typeCombo.highlightedIndex
                    }

                    background: Rectangle {
                        radius: 10
                        color: dialog.panelColor
                        border.width: 1
                        border.color: dialog.borderColor
                    }
                }
            }

            Item { Layout.fillHeight: true }
        }

        // ── Footer buttons ──
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 56
            radius: 16
            color: dialog.panelAltColor

            RowLayout {
                anchors.right: parent.right
                anchors.rightMargin: 16
                anchors.verticalCenter: parent.verticalCenter
                spacing: 10

                Button {
                    id: cancelBtn
                    text: "取消"
                    implicitWidth: 80
                    implicitHeight: 34
                    onClicked: {
                        dialog.cancelled()
                        dialog.close()
                    }

                    contentItem: Text {
                        text: cancelBtn.text
                        color: dialog.mutedInkColor
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        font.pixelSize: 12
                        font.family: dialog.bodyFontFamily
                    }

                    background: Rectangle {
                        radius: 10
                        color: cancelBtn.down ? Qt.lighter(dialog.panelColor, 1.2) : dialog.panelColor
                        border.width: 1
                        border.color: dialog.borderColor
                    }
                }

                Button {
                    id: confirmBtn
                    text: "确定"
                    implicitWidth: 100
                    implicitHeight: 34

                    contentItem: Text {
                        text: confirmBtn.text
                        color: tokens.pageSurfaceDeep
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        font.pixelSize: 12
                        font.bold: true
                        font.family: dialog.bodyFontFamily
                    }

                    background: Rectangle {
                        radius: 10
                        color: confirmBtn.down ? Qt.lighter(dialog.highlightColor, 1.15) : dialog.highlightColor
                    }

                    onClicked: {
                        var name = nameField.text.trim()
                        if (name.length === 0) {
                            name = "NewDevice"
                        }
                        dialog.deviceName = name
                        dialog.deviceType = typeCombo.currentText
                        dialog.confirmed(name, typeCombo.currentText)
                        dialog.close()
                    }
                }
            }
        }
    }
}
