pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../../../common/qml/theme" as SharedTokens
ComboBox {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: styledComboBox
    implicitHeight: 38

    property color inkColor: tokens.pageTextPrimary
    property color panelSoftColor: tokens.colorBorderSoft
    property color panelColor: tokens.colorBgBase
    property color highlightColor: tokens.pageAccentStrong
    property color borderColor: tokens.colorBorderSoft
    property color panelAltColor: tokens.pageSurfaceRaised
    property string bodyFontFamily: "Noto Sans CJK SC"

    delegate: ItemDelegate {
        id: comboDelegate
        required property var modelData
        width: styledComboBox.width
        contentItem: Text {
            text: comboDelegate.modelData
            color: styledComboBox.inkColor
            font.pixelSize: 12
            font.family: styledComboBox.bodyFontFamily
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            color: comboDelegate.highlighted ? styledComboBox.panelSoftColor : styledComboBox.panelColor
        }
    }

    contentItem: Text {
        leftPadding: 12
        rightPadding: 28
        text: styledComboBox.displayText
        color: styledComboBox.inkColor
        font.pixelSize: 12
        font.family: styledComboBox.bodyFontFamily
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
            context.fillStyle = styledComboBox.highlightColor
            context.fill()
        }
    }

    background: Rectangle {
        radius: 10
        color: styledComboBox.panelColor
        border.width: 1
        border.color: styledComboBox.borderColor
    }

    popup: Popup {
        y: styledComboBox.height + 4
        width: styledComboBox.width
        padding: 4
        background: Rectangle {
            radius: 12
            color: styledComboBox.panelAltColor
            border.width: 1
            border.color: styledComboBox.borderColor
        }
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: styledComboBox.popup.visible ? styledComboBox.delegateModel : null
            currentIndex: styledComboBox.highlightedIndex
        }
    }
}
