pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../../shared/designtokens" as SharedTokens

Rectangle {
    id: root

    property string currentPageTitle: ""
    property string currentPageTemplateLabel: ""
    property string selectedItemNodeLabel: ""
    property string currentTool: "select"
    property bool selectedLibraryActive: false
    property bool bottomPanelVisible: false
    property int canvasZoom: 100
    property var tokens: SharedTokens.HySharedDesignTokens {}
    property string panelColor: tokens.colorBgPanel
    property string panelAltColor: tokens.colorBgPanelAlt
    property string borderColor: tokens.colorBorder
    property string inkColor: tokens.colorTextPrimary
    property string mutedInkColor: tokens.colorTextSecondary
    property string accentColor: tokens.colorAccent
    property string headingFontFamily: "Bahnschrift"
    property string bodyFontFamily: "Segoe UI"
    property string monoFontFamily: "Consolas"

    signal insertRequested()
    signal toggleToolRequested()
    signal fitCanvasRequested()
    signal resetCanvasRequested()
    signal toggleBottomPanelRequested()
    signal zoomOutRequested()
    signal zoomInRequested()
    signal bringToFrontRequested()
    signal sendToBackRequested()
    signal duplicateRequested()
    signal deleteRequested()

    Layout.fillWidth: true
    radius: tokens.radiusMd
    color: panelColor
    border.width: tokens.borderThin
    border.color: borderColor
    implicitHeight: 48

    component CanvasToolButton: Button {
        id: toolButton
        implicitHeight: 32
        padding: 0

        contentItem: Text {
            text: toolButton.text
            color: toolButton.enabled ? root.inkColor : root.mutedInkColor
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: tokens.fontXs
            font.family: root.bodyFontFamily
            font.bold: true
        }

        background: Rectangle {
            radius: tokens.radiusSm
            color: toolButton.hovered ? Qt.lighter(root.panelAltColor, 1.05) : root.panelColor
            border.width: tokens.borderThin
            border.color: toolButton.enabled ? root.borderColor : Qt.darker(root.borderColor, 1.2)
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: tokens.spaceMd
        anchors.rightMargin: tokens.spaceMd
        spacing: tokens.spaceSm

        Label { text: root.currentPageTitle; color: root.inkColor; font.pixelSize: tokens.fontLg; font.bold: true; font.family: root.headingFontFamily }
        Label { text: root.currentPageTemplateLabel; color: root.accentColor; font.pixelSize: tokens.fontXs; font.family: root.monoFontFamily }
        Label { text: root.selectedItemNodeLabel.length > 0 ? ("Editing " + root.selectedItemNodeLabel) : "Canvas workspace"; color: root.mutedInkColor; font.pixelSize: tokens.fontXs; font.family: root.bodyFontFamily }
        Item { Layout.fillWidth: true }

        CanvasToolButton { text: "Insert"; enabled: root.selectedLibraryActive; onClicked: root.insertRequested() }
        CanvasToolButton { text: root.currentTool === "select" ? "Select" : "Pan"; onClicked: root.toggleToolRequested() }
        CanvasToolButton { text: "Fit"; implicitWidth: 52; onClicked: root.fitCanvasRequested() }
        CanvasToolButton { text: "Reset"; implicitWidth: 58; onClicked: root.resetCanvasRequested() }
        CanvasToolButton { text: root.bottomPanelVisible ? "Hide Panel" : "Show Panel"; implicitWidth: 88; onClicked: root.toggleBottomPanelRequested() }
        CanvasToolButton { text: "-"; implicitWidth: 36; onClicked: root.zoomOutRequested() }

        Rectangle {
            implicitWidth: 72
            implicitHeight: 32
            radius: tokens.radiusSm
            color: root.panelAltColor
            border.width: tokens.borderThin
            border.color: root.borderColor
            Text { anchors.centerIn: parent; text: root.canvasZoom + "%"; color: root.inkColor; font.pixelSize: tokens.fontSm; font.family: root.bodyFontFamily }
        }

        CanvasToolButton { text: "+"; implicitWidth: 36; onClicked: root.zoomInRequested() }
        CanvasToolButton { text: "Front"; implicitWidth: 56; enabled: root.selectedItemNodeLabel.length > 0; onClicked: root.bringToFrontRequested() }
        CanvasToolButton { text: "Back"; implicitWidth: 56; enabled: root.selectedItemNodeLabel.length > 0; onClicked: root.sendToBackRequested() }
        CanvasToolButton { text: "Duplicate"; enabled: root.selectedItemNodeLabel.length > 0; onClicked: root.duplicateRequested() }
        CanvasToolButton { text: "Delete"; enabled: root.selectedItemNodeLabel.length > 0; onClicked: root.deleteRequested() }
    }
}
