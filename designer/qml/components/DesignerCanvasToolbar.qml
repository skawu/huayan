pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property string currentPageTitle: ""
    property string currentPageTemplateLabel: ""
    property string selectedItemNodeLabel: ""
    property string currentTool: "select"
    property bool selectedLibraryActive: false
    property bool bottomPanelVisible: false
    property int canvasZoom: 100
    property string panelColor: "#0d1d2b"
    property string panelAltColor: "#132332"
    property string borderColor: "#214767"
    property string inkColor: "#dbe8f2"
    property string mutedInkColor: "#7e97ac"
    property string accentColor: "#2dc6ff"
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
    radius: 10
    color: panelColor
    border.width: 1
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
            font.pixelSize: 10
            font.family: root.bodyFontFamily
            font.bold: true
        }

        background: Rectangle {
            radius: 8
            color: toolButton.hovered ? Qt.lighter(root.panelAltColor, 1.05) : root.panelColor
            border.width: 1
            border.color: toolButton.enabled ? root.borderColor : Qt.darker(root.borderColor, 1.2)
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 8

        Label { text: root.currentPageTitle; color: root.inkColor; font.pixelSize: 15; font.bold: true; font.family: root.headingFontFamily }
        Label { text: root.currentPageTemplateLabel; color: root.accentColor; font.pixelSize: 10; font.family: root.monoFontFamily }
        Label { text: root.selectedItemNodeLabel.length > 0 ? ("Editing " + root.selectedItemNodeLabel) : "Canvas workspace"; color: root.mutedInkColor; font.pixelSize: 10; font.family: root.bodyFontFamily }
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
            radius: 8
            color: root.panelAltColor
            border.width: 1
            border.color: root.borderColor
            Text { anchors.centerIn: parent; text: root.canvasZoom + "%"; color: root.inkColor; font.pixelSize: 12; font.family: root.bodyFontFamily }
        }

        CanvasToolButton { text: "+"; implicitWidth: 36; onClicked: root.zoomInRequested() }
        CanvasToolButton { text: "Front"; implicitWidth: 56; enabled: root.selectedItemNodeLabel.length > 0; onClicked: root.bringToFrontRequested() }
        CanvasToolButton { text: "Back"; implicitWidth: 56; enabled: root.selectedItemNodeLabel.length > 0; onClicked: root.sendToBackRequested() }
        CanvasToolButton { text: "Duplicate"; enabled: root.selectedItemNodeLabel.length > 0; onClicked: root.duplicateRequested() }
        CanvasToolButton { text: "Delete"; enabled: root.selectedItemNodeLabel.length > 0; onClicked: root.deleteRequested() }
    }
}
