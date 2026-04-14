pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Window

ApplicationWindow {
    id: runtimeWindow
    width: 1280
    height: 800
    visible: true
    title: "Huayan SCADA Runtime"
    color: "#081119"
    visibility: Window.FullScreen
    flags: Qt.Window

    readonly property bool previewMode: typeof projectDocument === "undefined"
    readonly property var activeProjectModel: activeProjectDocument && activeProjectDocument.project ? activeProjectDocument.project : activeProjectDocument
    readonly property bool hasActivePages: !!(activeProjectModel && activeProjectModel.pages && activeProjectModel.pages.length > 0)
    readonly property bool overlaysEnabled: false
    readonly property var previewPages: [
        { id: "overview-page", label: "Overview" },
        { id: "process-page", label: "P0 Flow" },
        { id: "detail-page", label: "Detail" },
        { id: "video-page", label: "Video" },
        { id: "overview-p0-page", label: "P0 Overview" },
        { id: "video-p0-page", label: "P0 Video" }
    ]
    readonly property var previewProjectDocument: ({
        name: "Runtime Validation",
        entryPageId: "video-p0-page",
        designResolution: { width: 2200, height: 1080 },
        pages: [
            {
                id: "overview-page",
                title: "Central Control Overview",
                templateType: "overview",
                width: 2200,
                height: 1080,
                background: { color: "#08111a" },
                items: []
            },
            {
                id: "process-page",
                title: "P0 Mainline Conveying Monitor",
                templateType: "process-p0",
                width: 2200,
                height: 1080,
                background: { color: "#08111a" },
                items: []
            },
            {
                id: "detail-page",
                title: "Utility System Detail",
                templateType: "detail",
                width: 2200,
                height: 1080,
                background: { color: "#08111a" },
                items: []
            },
            {
                id: "video-page",
                title: "Joint Video Monitor",
                templateType: "video",
                width: 2200,
                height: 1080,
                background: { color: "#08111a" },
                items: []
            },
            {
                id: "overview-p0-page",
                title: "P0 Central Control Overview",
                templateType: "overview-p0",
                width: 2200,
                height: 1080,
                background: { color: "#08111a" },
                items: []
            },
            {
                id: "video-p0-page",
                title: "P0 Joint Video Command",
                templateType: "video-p0",
                width: 2200,
                height: 1080,
                background: { color: "#08111a" },
                items: []
            }
        ]
    })
    readonly property var activeProjectDocument: previewMode
                                           ? previewProjectDocument
                                           : ((typeof projectDocument !== "undefined") ? projectDocument : ({}))

    Shortcut {
        sequence: StandardKey.Cancel
        onActivated: runtimeWindow.visibility = runtimeWindow.visibility === Window.FullScreen ? Window.Windowed : Window.FullScreen
    }

    Shortcut {
        sequence: "F11"
        onActivated: runtimeWindow.visibility = runtimeWindow.visibility === Window.FullScreen ? Window.Windowed : Window.FullScreen
    }

    Shortcut {
        sequence: "Ctrl+Q"
        onActivated: Qt.quit()
    }

    Shortcut {
        sequence: "+"
        onActivated: runtimeScene.zoomIn()
    }

    Shortcut {
        sequence: "-"
        onActivated: runtimeScene.zoomOut()
    }

    Shortcut {
        sequence: "0"
        onActivated: runtimeScene.resetView()
    }

    Shortcut {
        sequence: "Left"
        onActivated: runtimeScene.panBy(40, 0)
    }

    Shortcut {
        sequence: "Right"
        onActivated: runtimeScene.panBy(-40, 0)
    }

    Shortcut {
        sequence: "Up"
        onActivated: runtimeScene.panBy(0, 40)
    }

    Shortcut {
        sequence: "Down"
        onActivated: runtimeScene.panBy(0, -40)
    }

    Shortcut {
        sequence: "1"
        enabled: runtimeWindow.previewMode
        onActivated: runtimeScene.selectPage("overview-page")
    }

    Shortcut {
        sequence: "2"
        enabled: runtimeWindow.previewMode
        onActivated: runtimeScene.selectPage("process-page")
    }

    Shortcut {
        sequence: "3"
        enabled: runtimeWindow.previewMode
        onActivated: runtimeScene.selectPage("detail-page")
    }

    Shortcut {
        sequence: "4"
        enabled: runtimeWindow.previewMode
        onActivated: runtimeScene.selectPage("video-page")
    }

    Shortcut {
        sequence: "5"
        enabled: runtimeWindow.previewMode
        onActivated: runtimeScene.selectPage("overview-p0-page")
    }

    Shortcut {
        sequence: "6"
        enabled: runtimeWindow.previewMode
        onActivated: runtimeScene.selectPage("video-p0-page")
    }

    RuntimeProjectScene {
        id: runtimeScene
        anchors.fill: parent
        projectDocument: runtimeWindow.activeProjectDocument
        validationMode: runtimeWindow.previewMode
        visible: runtimeWindow.hasActivePages
    }

    Timer {
        interval: 300
        running: runtimeWindow.previewMode
        repeat: false
        onTriggered: runtimeScene.resetView()
    }

    Rectangle {
        anchors.fill: parent
        visible: !runtimeWindow.hasActivePages
        color: "#081119"

        Column {
            anchors.centerIn: parent
            spacing: 10

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "No runtime page"
                color: "#d7e3ef"
                font.pixelSize: 28
                font.bold: true
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Load a project to start playback."
                color: "#7f95aa"
                font.pixelSize: 14
            }
        }
    }

    Item {
        id: diagnosticsOverlay
        anchors.fill: parent
        visible: runtimeWindow.overlaysEnabled

        Rectangle {
            anchors.top: parent.top
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.topMargin: 20
            radius: 12
            color: "#8a15263a"
            border.width: 1
            border.color: "#406b88"
            implicitWidth: 320
            implicitHeight: 40

            Text {
                anchors.centerIn: parent
                text: "Diagnostics overlay"
                color: "#dfeaf4"
                font.pixelSize: 14
            }
        }
    }

    Rectangle {
        visible: runtimeWindow.previewMode
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.topMargin: 24
        radius: 12
        color: "#66112536"
        border.width: 1
        border.color: "#2e6288"
        implicitWidth: 220
        implicitHeight: 38

        Text {
            anchors.centerIn: parent
            text: "Industrial Layout Preview"
            color: "#dbe8f2"
            font.pixelSize: 13
            font.bold: true
        }
    }

    Rectangle {
        visible: runtimeWindow.previewMode
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.topMargin: 24
        anchors.rightMargin: 24
        radius: 14
        color: "#66112536"
        border.width: 1
        border.color: "#2e6288"
        implicitWidth: pageSelectorRow.implicitWidth + 24
        implicitHeight: 44

        Row {
            id: pageSelectorRow
            anchors.centerIn: parent
            spacing: 8

            Repeater {
                model: runtimeWindow.previewPages

                delegate: Rectangle {
                    id: pageOption
                    required property var modelData

                    readonly property bool selected: runtimeScene.currentPage && runtimeScene.currentPage.id === modelData.id

                    width: 84
                    height: 26
                    radius: 10
                    color: selected ? "#143a54" : "#0d1d2b"
                    border.width: 1
                    border.color: selected ? "#2dc6ff" : "#214767"

                    Text {
                        anchors.centerIn: parent
                        text: pageOption.modelData.label
                        color: pageOption.selected ? "#dbe8f2" : "#7e97ac"
                        font.pixelSize: 11
                        font.bold: pageOption.selected
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: runtimeScene.selectPage(pageOption.modelData.id)
                    }
                }
            }
        }
    }

    Rectangle {
        visible: runtimeWindow.previewMode
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.leftMargin: 24
        anchors.bottomMargin: 24
        radius: 12
        color: "#8a0c1926"
        border.width: 1
        border.color: "#2e6288"
        implicitWidth: 360
        implicitHeight: 72

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 4

            Text {
                text: "Viewport  " + Math.round(runtimeScene.designWidth) + "x" + Math.round(runtimeScene.designHeight)
                color: "#dbe8f2"
                font.pixelSize: 12
                font.bold: true
            }

            Text {
                text: "Page  " + (runtimeScene.currentPageTitle || "None") + "   Zoom  " + Math.round(runtimeScene.userZoom * 100) + "%   Pan  " + Math.round(runtimeScene.panX) + ", " + Math.round(runtimeScene.panY)
                color: "#94afc3"
                font.pixelSize: 12
            }

            Text {
                text: "Overview / P0 flow / detail / video / P0 video templates active"
                color: "#7bc7ff"
                font.pixelSize: 11
            }
        }
    }

    Item {
        id: alarmBannerOverlay
        anchors.fill: parent
        visible: false
    }

    Item {
        id: authOverlay
        anchors.fill: parent
        visible: false
    }

    Item {
        id: pagePaletteOverlay
        anchors.fill: parent
        visible: false
    }
}
