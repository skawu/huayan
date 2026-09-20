pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../../../common/qml/theme" as SharedTokens
Item {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: root

    property var designerWindow

    component ToolbarButton: Button {
        id: toolbarButton
        implicitHeight: 34
        implicitWidth: 96
        padding: 0

        contentItem: Text {
            text: toolbarButton.text
            color: toolbarButton.down ? tokens.pageSurfaceDeep : tokens.pageTextPrimary
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: 13
            font.family: root.designerWindow.bodyFont
            font.bold: true
        }

        background: Rectangle {
            radius: 10
            color: toolbarButton.down ? root.designerWindow.highlight
                : toolbarButton.hovered ? Qt.lighter(root.designerWindow.panelSoft, 1.08)
                : root.designerWindow.panel
            border.width: 1
            border.color: toolbarButton.down ? Qt.lighter(root.designerWindow.highlight, 1.15) : root.designerWindow.border
        }
    }

    component StyledComboBox: ComboBox {
        id: styledComboBox
        implicitHeight: 38

        delegate: ItemDelegate {
            id: comboDelegate
            required property var modelData
            width: styledComboBox.width
            contentItem: Text {
                text: comboDelegate.modelData
                color: root.designerWindow.ink
                font.pixelSize: 12
                font.family: root.designerWindow.bodyFont
                verticalAlignment: Text.AlignVCenter
            }
            background: Rectangle {
                color: comboDelegate.highlighted ? root.designerWindow.panelSoft : root.designerWindow.panel
            }
        }

        contentItem: Text {
            leftPadding: 12
            rightPadding: 28
            text: styledComboBox.displayText
            color: root.designerWindow.ink
            font.pixelSize: 12
            font.family: root.designerWindow.bodyFont
            verticalAlignment: Text.AlignVCenter
        }

        indicator: Canvas {
            x: styledComboBox.width - width - 12
            y: styledComboBox.topPadding + (styledComboBox.availableHeight - height) / 2
            width: 10
            height: 6
            contextType: "2d"
            onPaint: {
                context.reset()
                context.moveTo(0, 0)
                context.lineTo(width, 0)
                context.lineTo(width / 2, height)
                context.closePath()
                context.fillStyle = root.designerWindow.highlight
                context.fill()
            }
        }

        background: Rectangle {
            radius: 10
            color: root.designerWindow.panel
            border.width: 1
            border.color: root.designerWindow.border
        }

        popup: Popup {
            y: styledComboBox.height + 4
            width: styledComboBox.width
            padding: 4
            background: Rectangle {
                radius: 12
                color: root.designerWindow.panelAlt
                border.width: 1
                border.color: root.designerWindow.border
            }
            contentItem: ListView {
                clip: true
                implicitHeight: contentHeight
                model: styledComboBox.popup.visible ? styledComboBox.delegateModel : null
                currentIndex: styledComboBox.highlightedIndex
            }
        }
    }
}