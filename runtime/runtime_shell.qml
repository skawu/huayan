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

    readonly property bool standaloneValidationMode: typeof projectDocument === "undefined"
    readonly property bool hasProjectPages: !!(projectDocumentRef && projectDocumentRef.pages && projectDocumentRef.pages.length > 0)
    readonly property bool overlaysEnabled: false
    readonly property var validationProjectDocument: ({
        name: "Runtime Validation",
        entryPageId: "validation-page",
        designResolution: { width: 1500, height: 900 },
        pages: [
            {
                id: "validation-page",
                title: "Validation Page",
                width: 1500,
                height: 900,
                background: { color: "#14324b" },
                items: []
            }
        ]
    })
    readonly property var projectDocumentRef: standaloneValidationMode
                                           ? validationProjectDocument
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

    RuntimeProjectScene {
        id: runtimeScene
        anchors.fill: parent
        projectDocument: runtimeWindow.projectDocumentRef
        visible: runtimeWindow.hasProjectPages
    }

    Rectangle {
        anchors.fill: parent
        visible: !runtimeWindow.hasProjectPages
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
        visible: runtimeWindow.standaloneValidationMode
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
            text: "RuntimeProjectScene Preview"
            color: "#dbe8f2"
            font.pixelSize: 13
            font.bold: true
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
