pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property var pageModel: null
    property int currentPageIndex: 0
    property string currentPageTitle: ""
    property string currentPageTemplateLabel: ""
    property color currentPageBackgroundColor: "#08111b"
    property string selectedItemNodeLabel: ""
    property string currentTool: "select"
    property bool selectedLibraryActive: false
    property bool bottomPanelVisible: true
    property string activeBottomPanel: "output"
    property string bottomPanelTitle: "输出"
    property string bottomPanelText: ""
    property int canvasZoom: 100
    property real canvasPanX: 0
    property real canvasPanY: 0
    property int currentPageWidth: 1920
    property int currentPageHeight: 1080
    property int layerCount: 0
    property color panelColor: "#101a26"
    property color panelAltColor: "#162332"
    property color panelSoftColor: "#1b2c3d"
    property color borderColor: "#23425f"
    property color highlightColor: "#4eb2ff"
    property color inkColor: "#e6f0fb"
    property color mutedInkColor: "#8da5bf"
    property color accentColor: "#20c997"
    property color canvasTone: "#0b1320"
    property color canvasGrid: "#193750"
    property color canvasFrame: "#234560"
    property string headingFontFamily: "Bahnschrift"
    property string bodyFontFamily: "Segoe UI"
    property string monoFontFamily: "Cascadia Mono"

    property alias canvasViewportItem: canvasViewport
    property alias canvasDropZoneItem: canvasDropZone
    property alias canvasItemsLayerItem: canvasItemsLayer

    signal switchPageRequested(int index)
    signal addPageRequested()
    signal removeCurrentPageRequested()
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
    signal clearSelectionRequested()
    signal panDeltaRequested(real deltaX, real deltaY)
    signal wheelZoomRequested(int delta)
    signal hideBottomPanelRequested()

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
            color: root.panelColor
            border.width: 1
            border.color: root.borderColor
            implicitHeight: 44

            RowLayout {
                anchors.fill: parent
                anchors.margins: 6
                spacing: 6

                Repeater {
                    model: root.pageModel

                    delegate: Rectangle {
                        id: pageTab
                        required property int index
                        required property string pageName
                        required property string templateName
                        implicitWidth: Math.max(100, pageTabLabel.implicitWidth + 30)
                        implicitHeight: 30
                        radius: 8
                        color: index === root.currentPageIndex ? root.panelSoftColor : "transparent"
                        border.width: 1
                        border.color: index === root.currentPageIndex ? root.highlightColor : "transparent"

                        Text {
                            id: pageTabLabel
                            anchors.centerIn: parent
                            text: pageTab.pageName + "  [" + pageTab.templateName + "]"
                            color: pageTab.index === root.currentPageIndex ? root.inkColor : root.mutedInkColor
                            font.pixelSize: 12
                            font.bold: pageTab.index === root.currentPageIndex
                            font.family: root.bodyFontFamily
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.switchPageRequested(pageTab.index)
                        }
                    }
                }

                Item { Layout.fillWidth: true }
                CanvasButton { text: "+ 页面"; onClicked: root.addPageRequested() }
                CanvasButton { text: "- 页面"; enabled: root.pageModel && root.pageModel.count > 1; onClicked: root.removeCurrentPageRequested() }
            }
        }

        DesignerCanvasToolbar {
            Layout.fillWidth: true
            currentPageTitle: root.currentPageTitle
            currentPageTemplateLabel: root.currentPageTemplateLabel
            selectedItemNodeLabel: root.selectedItemNodeLabel
            currentTool: root.currentTool
            selectedLibraryActive: root.selectedLibraryActive
            bottomPanelVisible: root.bottomPanelVisible
            canvasZoom: root.canvasZoom
            panelColor: root.panelColor
            panelAltColor: root.panelAltColor
            borderColor: root.borderColor
            inkColor: root.inkColor
            mutedInkColor: root.mutedInkColor
            accentColor: root.accentColor
            headingFontFamily: root.headingFontFamily
            bodyFontFamily: root.bodyFontFamily
            monoFontFamily: root.monoFontFamily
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
            color: root.canvasTone
            border.width: 1
            border.color: root.canvasFrame
            clip: true

            Rectangle {
                anchors.fill: parent
                gradient: Gradient {
                    GradientStop { position: 0.0; color: Qt.lighter(root.canvasTone, 1.05) }
                    GradientStop { position: 1.0; color: Qt.darker(root.canvasTone, 1.06) }
                }
            }

            Item {
                id: canvasDropZone
                width: root.currentPageWidth
                height: root.currentPageHeight
                scale: root.canvasZoom / 100.0
                transformOrigin: Item.TopLeft
                x: Math.round((canvasViewport.width - width * scale) / 2 + root.canvasPanX)
                y: Math.round((canvasViewport.height - height * scale) / 2 + root.canvasPanY)

                Rectangle {
                    anchors.fill: parent
                    color: root.currentPageBackgroundColor
                    border.width: 1
                    border.color: root.canvasFrame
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
                        border.color: root.canvasGrid
                        opacity: 0.55
                    }
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: parent.top
                    anchors.topMargin: 12
                    text: root.layerCount === 0 ? ("画布已就绪。先放置 " + root.currentPageTemplateLabel + " 相关块、工业组件或资源。") : ""
                    color: root.mutedInkColor
                    font.pixelSize: 13
                    font.family: root.bodyFontFamily
                }

                Item {
                    id: canvasItemsLayer
                    anchors.fill: parent
                    z: 1
                }

                MouseArea {
                    anchors.fill: parent
                    acceptedButtons: Qt.LeftButton
                    z: 0
                    enabled: root.currentTool === "select"
                    onPressed: root.clearSelectionRequested()
                }
            }

            MouseArea {
                anchors.fill: parent
                visible: root.currentTool === "pan"
                acceptedButtons: Qt.LeftButton
                hoverEnabled: true
                cursorShape: Qt.OpenHandCursor
                property real lastX: 0
                property real lastY: 0

                onPressed: function(mouse) {
                    lastX = mouse.x
                    lastY = mouse.y
                }

                onPositionChanged: function(mouse) {
                    root.panDeltaRequested(mouse.x - lastX, mouse.y - lastY)
                    lastX = mouse.x
                    lastY = mouse.y
                }
            }

            WheelHandler {
                target: null
                onWheel: function(event) {
                    if (event.angleDelta.y > 0) {
                        root.wheelZoomRequested(10)
                    } else if (event.angleDelta.y < 0) {
                        root.wheelZoomRequested(-10)
                    }
                }
            }
        }

        DesignerBottomPanel {
            Layout.fillWidth: true
            Layout.preferredHeight: 136
            bottomPanelVisible: root.bottomPanelVisible
            activeBottomPanel: root.activeBottomPanel
            bottomPanelTitle: root.bottomPanelTitle
            bottomPanelText: root.bottomPanelText
            panelColor: root.panelColor
            panelSoftColor: root.panelSoftColor
            borderColor: root.borderColor
            inkColor: root.inkColor
            mutedInkColor: root.mutedInkColor
            highlightColor: root.highlightColor
            bodyFontFamily: root.bodyFontFamily
            onHideRequested: root.hideBottomPanelRequested()
        }
    }

    component CanvasButton: Button {
        id: canvasButton
        implicitHeight: 30
        padding: 0

        contentItem: Text {
            text: canvasButton.text
            color: root.inkColor
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: 12
            font.bold: true
            font.family: root.bodyFontFamily
        }

        background: Rectangle {
            radius: 8
            color: canvasButton.down ? Qt.darker(root.panelSoftColor, 1.15) : root.panelAltColor
            border.width: 1
            border.color: root.borderColor
        }
    }
}
