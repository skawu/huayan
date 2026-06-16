pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components" as DesignerComponents

Rectangle {
    id: root

    readonly property alias canvasViewportItem: canvasViewport
    readonly property alias canvasDropZoneItem: canvasDropZone
    readonly property alias canvasItemsLayerItem: canvasItemsLayer

    property bool hasProject: false
    property string currentPageTitle: ""
    property string currentPageTemplateLabel: ""
    property int currentPageIndex: 0
    property var selectedItem: null
    property string selectedItemNodeLabel: selectedItem && selectedItem.nodeLabel ? selectedItem.nodeLabel : ""
    property string currentTool: "select"
    property bool selectedLibraryActive: false
    property bool bottomPanelVisible: true
    property string activeBottomPanel: "output"
    property string bottomPanelTitle: "Output"
    property string bottomPanelText: ""
    property int canvasZoom: 100
    property real canvasPanX: 0
    property real canvasPanY: 0
    property int currentPageWidth: 1920
    property int currentPageHeight: 1080
    property color currentPageBackgroundColor: "#08111b"
    property color canvasTone: "#0b1320"
    property color canvasGrid: "#193750"
    property color canvasFrame: "#234560"
    property color panel: "#101a26"
    property color panelColor: panel
    property color panelAlt: "#162332"
    property color panelAltColor: panelAlt
    property color panelSoftColor: panelAlt
    property color border: "#23425f"
    property color borderColor: border
    property color ink: "#e6f0fb"
    property color inkColor: ink
    property color mutedInk: "#8da5bf"
    property color mutedInkColor: mutedInk
    property color accent: "#20c997"
    property color accentColor: accent
    property color highlightColor: accent
    property string headingFont: "Bahnschrift"
    property string headingFontFamily: headingFont
    property string bodyFont: "Segoe UI"
    property string bodyFontFamily: bodyFont
    property string monoFont: "Cascadia Mono"
    property string monoFontFamily: monoFont
    property var pageModel: []
    property var layerModel: []
    property int layerCount: Array.isArray(layerModel) ? layerModel.length : ((layerModel && layerModel.count !== undefined) ? layerModel.count : 0)
    property var canvasItemsLayer: null
    property string selectedObjectSummary: ""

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
    signal switchPage(int index)
    signal selectCanvasItem(var item, string message)
    signal widgetComponentDropped(string widgetType, string displayName, int dropX, int dropY)

    Layout.fillWidth: true
    Layout.fillHeight: true
    color: canvasTone

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        Rectangle {
            Layout.fillWidth: true
            radius: 10
            color: panel
            border.width: 1
            border.color: border
            implicitHeight: 44

            RowLayout {
                anchors.fill: parent
                anchors.margins: 6
                spacing: 6

                Repeater {
                    model: pageModel

                    delegate: Rectangle {
                        required property int index
                        required property string pageName
                        required property string templateName
                        implicitWidth: Math.max(100, pageTabLabel.implicitWidth + 30)
                        implicitHeight: 30
                        radius: 8
                        color: index === 0 ? panelAlt : "transparent"
                        border.width: 1
                        border.color: index === 0 ? accent : "transparent"

                        Text {
                            id: pageTabLabel
                            anchors.centerIn: parent
                            text: pageName + "  [" + templateName + "]"
                            color: index === 0 ? ink : mutedInk
                            font.pixelSize: 12
                            font.bold: index === 0
                            font.family: bodyFont
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.switchPage(index)
                        }
                    }
                }

                Item { Layout.fillWidth: true }
                CanvasButton { text: "+ Page"; onClicked: {} }
                CanvasButton { text: "- Page"; enabled: pageModel.length > 1; onClicked: {} }
            }
        }

        DesignerComponents.DesignerCanvasToolbar {
            Layout.fillWidth: true
            currentPageTitle: root.currentPageTitle
            currentPageTemplateLabel: root.currentPageTemplateLabel
            selectedItemNodeLabel: root.selectedItem ? root.selectedItem.nodeLabel : ""
            currentTool: root.currentTool
            selectedLibraryActive: root.selectedLibraryActive
            bottomPanelVisible: root.bottomPanelVisible
            canvasZoom: root.canvasZoom
            panelColor: root.panel
            panelAltColor: root.panelAlt
            borderColor: root.border
            inkColor: root.ink
            mutedInkColor: root.mutedInk
            accentColor: root.accent
            headingFontFamily: root.headingFont
            bodyFontFamily: root.bodyFont
            monoFontFamily: root.monoFont
            onInsertRequested: root.insertRequested()
            onToggleToolRequested: root.toggleToolRequested()
            onFitCanvasRequested: root.fitCanvasRequested()
            onResetCanvasRequested: root.resetCanvasRequested()
            onToggleBottomPanelRequested: root.toggleBottomPanelRequested()
            onZoomOutRequested: root.zoomOutRequested()
            onZoomInRequested: root.zoomInRequested()
            onBringToFrontRequested: root.bringToFrontRequested()
            onSendToBackRequested: root.sendToBackRequested()
            onDuplicateRequested: root.duplicateRequested()
            onDeleteRequested: root.deleteRequested()
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            id: canvasViewport
            radius: 14
            color: canvasTone
            border.width: 1
            border.color: canvasFrame
            clip: true

            Rectangle {
                anchors.fill: parent
                gradient: Gradient {
                    GradientStop { position: 0.0; color: Qt.lighter(canvasTone, 1.05) }
                    GradientStop { position: 1.0; color: Qt.darker(canvasTone, 1.06) }
                }
            }

            Item {
                id: emptyStateOverlay
                anchors.fill: parent
                visible: !root.hasProject

                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 16

                    Rectangle {
                        implicitWidth: 64
                        implicitHeight: 64
                        radius: 16
                        color: accent
                        opacity: 0.15

                        Text {
                            anchors.centerIn: parent
                            text: "▣"
                            color: accent
                            font.pixelSize: 28
                            font.bold: true
                        }
                    }

                    Text {
                        text: "No Project"
                        color: ink
                        font.pixelSize: 18
                        font.bold: true
                        font.family: headingFont
                        Layout.alignment: Qt.AlignHCenter
                    }

                    Text {
                        text: "Open or create a project to start designing."
                        color: mutedInk
                        font.pixelSize: 12
                        font.family: bodyFont
                        Layout.alignment: Qt.AlignHCenter
                    }
                }
            }

            Item {
                id: canvasDropZone
                width: currentPageWidth
                height: currentPageHeight
                scale: canvasZoom / 100.0
                transformOrigin: Item.TopLeft
                x: Math.round((canvasViewport.width - width * scale) / 2 + canvasPanX)
                y: Math.round((canvasViewport.height - height * scale) / 2 + canvasPanY)
                visible: root.hasProject

                Rectangle {
                    anchors.fill: parent
                    color: currentPageBackgroundColor
                    border.width: 1
                    border.color: canvasFrame
                }

                Repeater {
                    model: 32

                    Rectangle {
                        required property int index
                        x: (index % 8) * ((canvasDropZone.width - 1) / 8)
                        y: Math.floor(index / 8) * ((canvasDropZone.height - 1) / 4)
                        width: (canvasDropZone.width - 1) / 8
                        height: (canvasDropZone.height - 1) / 4
                        color: "transparent"
                        border.width: 1
                        border.color: canvasGrid
                        opacity: 0.55
                    }
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: parent.top
                    anchors.topMargin: 12
                    text: layerModel.length === 0 ? ("Canvas ready. Start with " + currentPageTemplateLabel + " blocks, process glyphs, or industrial assets.") : ""
                    color: mutedInk
                    font.pixelSize: 13
                    font.family: bodyFont
                }

                Item {
                    id: canvasItemsLayer
                    anchors.fill: parent
                    z: 1
                }

                // ── Widget 组件拖放区 ──
                DropArea {
                    id: widgetDropArea
                    anchors.fill: parent
                    z: 2
                    keys: ["application/x-widget-component"]

                    onEntered: function(dragEvent) {
                        dragEvent.accepted = true
                    }

                    onDropped: function(dropEvent) {
                        if (dropEvent.keys.indexOf("application/x-widget-component") >= 0) {
                            var raw = dropEvent.getDataAsString("application/x-widget-component")
                            if (raw && raw.length > 0) {
                                var widgetInfo = JSON.parse(raw)
                                var dropX = Math.max(0, Math.round(dropEvent.x))
                                var dropY = Math.max(0, Math.round(dropEvent.y))
                                // Emit a signal upward to HyDesignerWindow
                                root.widgetComponentDropped(
                                    widgetInfo.type || widgetInfo.name || "",
                                    widgetInfo.displayName || widgetInfo.type || "",
                                    dropX,
                                    dropY
                                )
                            }
                            dropEvent.accept()
                        }
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    acceptedButtons: Qt.LeftButton
                    z: 0
                    enabled: currentTool === "select"
                    onPressed: {}
                }
            }

            MouseArea {
                anchors.fill: parent
                visible: currentTool === "pan"
                acceptedButtons: Qt.LeftButton
                hoverEnabled: true
                cursorShape: Qt.OpenHandCursor
                property real lastX: 0
                property real lastY: 0

                onPressed: {
                    lastX = mouse.x
                    lastY = mouse.y
                }

                onPositionChanged: {
                    canvasPanX += mouse.x - lastX
                    canvasPanY += mouse.y - lastY
                    lastX = mouse.x
                    lastY = mouse.y
                }
            }

            WheelHandler {
                target: null
                onWheel: function(event) {
                    if (event.angleDelta.y > 0) {
                        canvasZoom = Math.min(300, canvasZoom + 10)
                    } else if (event.angleDelta.y < 0) {
                        canvasZoom = Math.max(25, canvasZoom - 10)
                    }
                }
            }
        }

        DesignerComponents.DesignerBottomPanel {
            Layout.fillWidth: true
            Layout.preferredHeight: 136
            bottomPanelVisible: root.bottomPanelVisible
            activeBottomPanel: "output"
            bottomPanelTitle: "Output"
            bottomPanelText: "> " + currentPageTitle + "  [" + currentPageTemplateLabel + "]\n> Selected: " + selectedObjectSummary
            panelColor: root.panel
            panelSoftColor: panelAlt
            borderColor: root.border
            inkColor: root.ink
            mutedInkColor: root.mutedInk
            highlightColor: accent
            bodyFontFamily: root.bodyFont
            onHideRequested: root.toggleBottomPanelRequested()
        }
    }

    component CanvasButton: Button {
        id: canvasButton
        implicitHeight: 34
        implicitWidth: 92
        padding: 0

        contentItem: Text {
            text: canvasButton.text
            color: canvasButton.enabled ? "#d7e2ef" : "#5e7389"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: 12
            font.family: bodyFont
            font.bold: true
        }

        background: Rectangle {
            radius: 10
            color: canvasButton.hovered ? Qt.lighter(panelAlt, 1.05) : panel
            border.width: 1
            border.color: canvasButton.enabled ? border : "#162634"
        }
    }
}
