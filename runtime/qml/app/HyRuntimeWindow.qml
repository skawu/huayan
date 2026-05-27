pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Window
import "../components" as RuntimeComponents

Item {
    id: runtimeWindow
    width: 1280
    height: 800

    property string runtimeState: "welcome"
    property string runtimeStatus: "normal"
    property int activeAlarmCount: 0
    property bool dataConnected: true
    property string errorTitle: ""
    property string errorPath: ""
    property string errorReason: ""
    property string errorDetails: ""
    property string errorLogPath: ""
    property string projectFilePath: ""
    property var projectDocument: ({})
    property bool diagnosticsVisible: false

    readonly property bool previewMode: typeof projectDocument === "undefined" || !projectDocument || Object.keys(projectDocument).length === 0
    readonly property var activeProjectModel: activeProjectDocument && activeProjectDocument.project ? activeProjectDocument.project : activeProjectDocument
    readonly property bool hasActivePages: !!(activeProjectModel && activeProjectModel.pages && activeProjectModel.pages.length > 0)
    readonly property bool overlaysEnabled: diagnosticsVisible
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

    function automationArgumentValue(flagName) {
        var args = Qt.application.arguments || []
        for (var i = 0; i < args.length - 1; ++i) {
            if (args[i] === flagName) {
                return args[i + 1]
            }
        }
        return ""
    }

    function tryLoadProject(filePath) {
        runtimeState = "loading"
        projectFilePath = filePath

        try {
            if (filePath.length > 0) {
                runtimeState = "running"
            } else {
                runtimeState = "welcome"
            }
        } catch (e) {
            errorTitle = "加载失败"
            errorPath = filePath
            errorReason = e.message || "未知错误"
            errorDetails = "项目文件加载过程中发生错误，请检查文件路径是否正确。"
            runtimeState = "error"
        }
    }

    function enterWelcome() {
        runtimeState = "welcome"
        projectFilePath = ""
    }

    function exitRuntime() {
        Qt.quit()
    }

    StackView {
        id: mainStack
        anchors.fill: parent
        initialItem: welcomePage
        replaceEnter: Transition {
            PropertyAnimation {
                property: "opacity"
                from: 0
                to: 1
                duration: 300
            }
            PropertyAnimation {
                property: "scale"
                from: 0.95
                to: 1
                duration: 300
            }
        }
        replaceExit: Transition {
            PropertyAnimation {
                property: "opacity"
                from: 1
                to: 0
                duration: 300
            }
            PropertyAnimation {
                property: "scale"
                from: 1
                to: 0.95
                duration: 300
            }
        }

        Component {
            id: welcomePage

            RuntimeComponents.RuntimeWelcomePage {
                anchors.fill: parent
                onOpenProjectRequested: {
                    var filePath = automationArgumentValue("--project")
                    if (filePath.length > 0) {
                        tryLoadProject(filePath)
                    } else {
                        tryLoadProject("examples/projects/v1/huayan-v1-baseline.hy")
                    }
                }
                onOpenSampleRequested: {
                    tryLoadProject("examples/projects/v1/huayan-v1-baseline.hy")
                }
                onOpenRecentRequested: function(filePath) {
                    tryLoadProject(filePath)
                }
                onViewLogsRequested: {
                }
                onExitRequested: {
                    exitRuntime()
                }
            }
        }

        Component {
            id: runningPage

            Item {
                anchors.fill: parent

                HyRuntimeScene {
                    id: runtimeScene
                    anchors.fill: parent
                    anchors.bottomMargin: 28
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
                    anchors.left: parent.left
                    anchors.topMargin: 24
                    anchors.leftMargin: 24
                    radius: 8
                    color: "#66112536"
                    border.width: 1
                    border.color: "#2e6288"
                    implicitWidth: 140
                    implicitHeight: 28

                    Row {
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 8

                        Repeater {
                            model: [1, 2, 3, 4, 5, 6]

                            delegate: Rectangle {
                                required property int modelData

                                implicitWidth: 18
                                implicitHeight: 18
                                radius: 6
                                color: "#1e3a52"
                                border.width: 1
                                border.color: "#3a6a8f"

                                Text {
                                    anchors.centerIn: parent
                                    text: modelData
                                    color: "#8eb8d8"
                                    font.pixelSize: 11
                                    font.bold: true
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        var pageIds = ["overview-page", "process-page", "detail-page", "video-page", "overview-p0-page", "video-p0-page"]
                                        runtimeScene.selectPage(pageIds[modelData - 1])
                                    }
                                }
                            }
                        }
                    }
                }

                RuntimeComponents.RuntimeStatusBar {
                    anchors.bottom: parent.bottom
                    anchors.left: parent.left
                    anchors.right: parent.right
                    status: runtimeWindow.runtimeStatus
                    alarmCount: runtimeWindow.activeAlarmCount
                    dataConnected: runtimeWindow.dataConnected
                    projectName: runtimeWindow.activeProjectDocument ? (runtimeWindow.activeProjectDocument.name || "") : ""
                    currentPage: runtimeScene.currentPageTitle
                }

                RuntimeComponents.TagMetadataDisplay {
                    id: tagMetaDisplay
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.rightMargin: 12
                    anchors.bottomMargin: 40
                    width: 280
                    height: 120
                    visible: runtimeState === "running"
                    dataBridge: typeof runtimeDataBridge !== "undefined" ? runtimeDataBridge : null
                    tagName: "temperature"
                }
            }
        }

        Component {
            id: errorPage

            RuntimeComponents.RuntimeErrorPage {
                anchors.fill: parent
                errorTitle: runtimeWindow.errorTitle
                errorPath: runtimeWindow.errorPath
                errorReason: runtimeWindow.errorReason
                errorDetails: runtimeWindow.errorDetails
                errorLogPath: runtimeWindow.errorLogPath
                onBackRequested: enterWelcome()
                onExitRequested: exitRuntime()
            }
        }
    }

    Connections {
        target: runtimeWindow
        function onRuntimeStateChanged() {
            if (runtimeState === "welcome") {
                mainStack.replace(welcomePage)
            } else if (runtimeState === "running") {
                mainStack.replace(runningPage)
            } else if (runtimeState === "error") {
                mainStack.replace(errorPage)
            }
        }
    }

    Component.onCompleted: {
        var projectArg = automationArgumentValue("--project")
        if (projectArg.length > 0) {
            tryLoadProject(projectArg)
        }
    }

    Shortcut {
        sequence: StandardKey.Cancel
        onActivated: {
            var w = runtimeWindow.Window.window
            if (w) w.visibility = w.visibility === Window.FullScreen ? Window.Windowed : Window.FullScreen
        }
    }

    Shortcut {
        sequence: "F11"
        onActivated: {
            var w = runtimeWindow.Window.window
            if (w) w.visibility = w.visibility === Window.FullScreen ? Window.Windowed : Window.FullScreen
        }
    }

    Shortcut {
        sequence: "Ctrl+Q"
        onActivated: Qt.quit()
    }

    Shortcut {
        sequence: "+"
        enabled: runtimeState === "running"
        onActivated: runtimeScene ? runtimeScene.zoomIn() : {}
    }

    Shortcut {
        sequence: "-"
        enabled: runtimeState === "running"
        onActivated: runtimeScene ? runtimeScene.zoomOut() : {}
    }

    Shortcut {
        sequence: "0"
        enabled: runtimeState === "running"
        onActivated: runtimeScene ? runtimeScene.resetView() : {}
    }

    Shortcut {
        sequence: "Left"
        enabled: runtimeState === "running"
        onActivated: runtimeScene ? runtimeScene.panBy(40, 0) : {}
    }

    Shortcut {
        sequence: "Right"
        enabled: runtimeState === "running"
        onActivated: runtimeScene ? runtimeScene.panBy(-40, 0) : {}
    }

    Shortcut {
        sequence: "Up"
        enabled: runtimeState === "running"
        onActivated: runtimeScene ? runtimeScene.panBy(0, 40) : {}
    }

    Shortcut {
        sequence: "Down"
        enabled: runtimeState === "running"
        onActivated: runtimeScene ? runtimeScene.panBy(0, -40) : {}
    }

    Shortcut {
        sequence: "1"
        enabled: runtimeState === "running" && runtimeWindow.previewMode
        onActivated: runtimeScene ? runtimeScene.selectPage("overview-page") : {}
    }

    Shortcut {
        sequence: "2"
        enabled: runtimeState === "running" && runtimeWindow.previewMode
        onActivated: runtimeScene ? runtimeScene.selectPage("process-page") : {}
    }

    Shortcut {
        sequence: "3"
        enabled: runtimeState === "running" && runtimeWindow.previewMode
        onActivated: runtimeScene ? runtimeScene.selectPage("detail-page") : {}
    }

    Shortcut {
        sequence: "4"
        enabled: runtimeState === "running" && runtimeWindow.previewMode
        onActivated: runtimeScene ? runtimeScene.selectPage("video-page") : {}
    }

    Shortcut {
        sequence: "5"
        enabled: runtimeState === "running" && runtimeWindow.previewMode
        onActivated: runtimeScene ? runtimeScene.selectPage("overview-p0-page") : {}
    }

    Shortcut {
        sequence: "6"
        enabled: runtimeState === "running" && runtimeWindow.previewMode
        onActivated: runtimeScene ? runtimeScene.selectPage("video-p0-page") : {}
    }

    Shortcut {
        sequence: "F12"
        onActivated: runtimeWindow.diagnosticsVisible = !runtimeWindow.diagnosticsVisible
    }

    Item {
        id: diagnosticsOverlay
        anchors.fill: parent
        visible: runtimeWindow.overlaysEnabled

        // ── Tag quality stats ──
        readonly property int totalTags: typeof tagManager === "undefined" ? 0
            : (tagManager.getAllTags ? tagManager.getAllTags().length : 0)
        readonly property var allTagNames: typeof tagManager === "undefined" ? []
            : (tagManager.getAllTags ? tagManager.getAllTags() : [])
        property int goodCount: 0
        property int staleCount: 0
        property int badCount: 0
        property int unknownCount: 0
        property int offlineCount: 0
        readonly property int bindingTotal: typeof bindingEngine === "undefined" ? 0
            : (bindingEngine.bindingIds ? bindingEngine.bindingIds().length : 0)

        Timer {
            id: diagRefreshTimer
            interval: 2000
            repeat: true
            running: runtimeWindow.diagnosticsVisible && runtimeState === "running"
            onTriggered: diagnosticsOverlay.refreshTagStats()
        }

        function refreshTagStats() {
            goodCount = 0; staleCount = 0; badCount = 0; unknownCount = 0; offlineCount = 0
            const names = allTagNames
            for (var i = 0; i < names.length; i++) {
                var info = tagManager.getTagInfo(names[i])
                var q = info && info.quality ? info.quality : ""
                if (q === "good") goodCount++
                else if (q === "stale") staleCount++
                else if (q === "bad") badCount++
                else if (q === "disconnected") offlineCount++
                else unknownCount++
            }
        }

        Rectangle {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.topMargin: 20
            anchors.rightMargin: 20
            radius: 12
            color: "#d915263a"
            border.width: 1
            border.color: "#6090b0"
            width: 300
            height: childrenRect.height + 32

            Column {
                x: 16; y: 16
                width: parent.width - 32
                spacing: 8

                // ── Header row ──
                Row {
                    width: parent.width
                    spacing: 8
                    Text {
                        text: "Runtime Diagnostics"
                        color: "#dfeaf4"
                        font.pixelSize: 14
                        font.bold: true
                    }
                    Item { width: parent.width - closeBtn.width - 8; height: 1 }
                    Text {
                        id: closeBtn
                        text: "✕"
                        color: "#9bb8da"
                        font.pixelSize: 14
                        MouseArea {
                            anchors.fill: parent
                            anchors.margins: -4
                            onClicked: runtimeWindow.diagnosticsVisible = false
                            cursorShape: Qt.PointingHandCursor
                        }
                    }
                }

                Rectangle { width: parent.width; height: 1; color: "#406b88" }

                // ── Runtime state ──
                Row {
                    width: parent.width; spacing: 8
                    Text { text: "Runtime:"; color: "#9bb8da"; font.pixelSize: 12 }
                    Item { width: 1; height: 1 }
                    Text {
                        text: runtimeWindow.runtimeState
                        color: runtimeState === "running" ? "#6fcf97"
                             : runtimeState === "error" ? "#e74c3c" : "#f0c040"
                        font.pixelSize: 12; font.bold: true
                    }
                }

                // ── DataBridge ──
                Row {
                    width: parent.width; spacing: 8
                    Text { text: "DataBridge:"; color: "#9bb8da"; font.pixelSize: 12 }
                    Item { width: 1; height: 1 }
                    Text {
                        text: runtimeWindow.dataConnected ? "connected" : "disconnected"
                        color: runtimeWindow.dataConnected ? "#6fcf97" : "#e74c3c"
                        font.pixelSize: 12; font.bold: true
                    }
                }

                Rectangle { width: parent.width; height: 1; color: "#304b60" }

                // ── Tag stats ──
                Column {
                    width: parent.width; spacing: 4
                    Text { text: "Tags: " + diagnosticsOverlay.totalTags; color: "#dfeaf4"; font.pixelSize: 12; font.bold: true }
                    Row {
                        width: parent.width; spacing: 4
                        Text { text: "Good"; color: "#6fcf97"; font.pixelSize: 11 }
                        Text { text: diagnosticsOverlay.goodCount; color: "#dfeaf4"; font.pixelSize: 11 }
                        Item { width: 1; height: 1 }
                        Text { text: "Stale"; color: "#f0c040"; font.pixelSize: 11 }
                        Text { text: diagnosticsOverlay.staleCount; color: "#dfeaf4"; font.pixelSize: 11 }
                    }
                    Row {
                        width: parent.width; spacing: 4
                        Text { text: "Bad"; color: "#e74c3c"; font.pixelSize: 11 }
                        Text { text: diagnosticsOverlay.badCount; color: "#dfeaf4"; font.pixelSize: 11 }
                        Item { width: 1; height: 1 }
                        Text { text: "Offline"; color: "#95a5a6"; font.pixelSize: 11 }
                        Text { text: diagnosticsOverlay.offlineCount; color: "#dfeaf4"; font.pixelSize: 11 }
                    }
                    Text { text: "Unknown: " + diagnosticsOverlay.unknownCount; color: "#7f8c8d"; font.pixelSize: 11 }
                }

                Rectangle { width: parent.width; height: 1; color: "#304b60" }

                // ── Binding stats ──
                Row {
                    width: parent.width; spacing: 8
                    Text { text: "Bindings:"; color: "#9bb8da"; font.pixelSize: 12 }
                    Item { width: 1; height: 1 }
                    Text { text: diagnosticsOverlay.bindingTotal; color: "#dfeaf4"; font.pixelSize: 12; font.bold: true }
                }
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
