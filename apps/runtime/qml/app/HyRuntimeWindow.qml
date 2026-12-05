pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Window
import QtQuick.Dialogs
import "../components" as RuntimeComponents

import "../theme" as Theme

Item {
    property var tokens: Theme.HyDesignTokens
    id: runtimeWindow
    width: parent ? parent.width : 1366
    height: parent ? parent.height : 768

    property string runtimeState: "welcome"
    property string runtimeStatus: "normal"
    property int activeAlarmCount: 0
    // #1177 Runtime 贯通：顶栏/诊断的「连线态」随真实 broker 连接翻转（诚实合规，不冒充），
    // 与 dataSourceMode 的 online-readonly/simulated 呼应；默认 fail-closed（无连线即离线）。
    property bool dataConnected: (typeof mqttDataBridge !== "undefined" && mqttDataBridge) ? mqttDataBridge.connected : false
    // Data provenance is independent from connectivity and is never inferred
    // merely from a disconnected broker. A real project with zero authorized
    // sessions is OFFLINE, not SIMULATED; only the explicitly selected builtin
    // preview or actual mock mode may present invented/example values as mock.
    // Connection alone does not establish that every individual tag is Good.
    property bool assetPreviewMode: false
    readonly property bool explicitMockMode: (typeof mqttDataBridge !== "undefined"
                                               && mqttDataBridge) ? mqttDataBridge.mockMode : false
    // The C++ composition root reports actual MockTagStore selection; CLI
    // defaults are not a source of truth when a real canonical tag set won.
    readonly property bool mockTagStoreActive:
        (typeof runtimeMockTagBackendActive !== "undefined") ? runtimeMockTagBackendActive : false
    readonly property string dataSourceMode:
        (assetPreviewMode || previewMode || explicitMockMode || mockTagStoreActive) ? "simulated"
        : dataConnected ? "online-readonly" : "offline"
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
                background: { color: tokens.pageSurfaceDeep },
                items: []
            },
            {
                id: "process-page",
                title: "P0 Mainline Conveying Monitor",
                templateType: "process-p0",
                width: 2200,
                height: 1080,
                background: { color: tokens.pageSurfaceDeep },
                items: []
            },
            {
                id: "detail-page",
                title: "Utility System Detail",
                templateType: "detail",
                width: 2200,
                height: 1080,
                background: { color: tokens.pageSurfaceDeep },
                items: []
            },
            {
                id: "video-page",
                title: "Joint Video Monitor",
                templateType: "video",
                width: 2200,
                height: 1080,
                background: { color: tokens.pageSurfaceDeep },
                items: []
            },
            {
                id: "overview-p0-page",
                title: "P0 Central Control Overview",
                templateType: "overview-p0",
                width: 2200,
                height: 1080,
                background: { color: tokens.pageSurfaceDeep },
                items: []
            },
            {
                id: "video-p0-page",
                title: "P0 Joint Video Command",
                templateType: "video-p0",
                width: 2200,
                height: 1080,
                background: { color: tokens.pageSurfaceDeep },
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

        // #1177 阶段②：真正摄取 .hy（复用 #983 canonical 加载链，fail-closed）。
        // 加载成功后把真实工程投影喂给本窗口 projectDocument（进而喂 HyRuntimeScene），
        // 替换硬编码 demo；失败则进入 Error 态并展示 canonical 给出的用户可见原因。
        var doc = runtimeProjectLoader.loadFromPath(filePath)
        if (runtimeProjectLoader.ok) {
            projectDocument = doc
            runtimeState = "running"
        } else {
            errorTitle = "加载失败"
            errorPath = filePath
            errorReason = runtimeProjectLoader.loadMessage
            errorDetails = runtimeProjectLoader.loadDetail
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

            RuntimeComponents.HyRuntimeWelcomePage {
                // StackView owns this page's size and transition positioning.
                // Anchoring the root conflicts with StackView positioning.
                onOpenProjectRequested: {
                    var filePath = automationArgumentValue("--project")
                    if (filePath.length > 0) {
                        tryLoadProject(filePath)
                    } else {
                        // #1177 端到端：未指定 --project 时由用户用文件对话框选择任意 .hy
                        // （Designer 导出的 canonical 工程，或任意合规 .hy）。
                        openProjectDialog.open()
                    }
                }
                onOpenSampleRequested: {
                    // #1177 端到端：默认样例指向 canonical 泵站工程（含真实 content.data.tags），
                    // 替代 legacy v1 样例（canonical-only 规则下会 fail-closed）。
                    tryLoadProject("examples/projects/pump-station-monitoring-canonical.hy")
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
                // StackView sizes the page; its child scene fills this Item.
                // Do not anchor the StackView-managed page root.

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
                    border.color: tokens.pageSurfacePanel
                    implicitWidth: 220
                    implicitHeight: 38

                    Text {
                        anchors.centerIn: parent
                        text: "Industrial Layout Preview"
                        color: tokens.pageTextPrimary
                        font.pixelSize: 13
                        font.bold: true
                    }
                }

                RuntimeComponents.HyRuntimeStatusBar {
                    anchors.bottom: parent.bottom
                    anchors.left: parent.left
                    anchors.right: parent.right
                    status: runtimeWindow.runtimeStatus
                    alarmCount: runtimeWindow.activeAlarmCount
                    dataConnected: runtimeWindow.dataConnected
                    dataSourceMode: runtimeWindow.dataSourceMode
                    projectName: runtimeWindow.activeProjectDocument ? (runtimeWindow.activeProjectDocument.name || "") : ""
                    currentPage: runtimeScene.currentPageTitle
                }

                // 正常运行画面以工程画布为主：连接入口只保留一个明确、可操作的
                // 工具按钮；Broker URL/授权细节放进按需打开的设置对话框。
                Button {
                    id: connectionSettingsButton
                    objectName: "runtimeConnectionSettingsButton"
                    anchors.top: parent.top
                    anchors.right: parent.right
                    anchors.topMargin: 12
                    anchors.rightMargin: 128
                    z: 50
                    visible: runtimeState === "running"
                    text: runtimeWindow.dataConnected ? "连接 · 已建立" : "连接设置"
                    font.pixelSize: 11
                    onClicked: brokerSettingsDialog.open()
                }

                Dialog {
                    id: brokerSettingsDialog
                    objectName: "runtimeConnectionSettingsDialog"
                    modal: true
                    x: (parent.width - width) / 2
                    y: (parent.height - height) / 2
                    width: 380
                    height: contentItem ? contentItem.implicitHeight + 32 : 300
                    padding: 0
                    closePolicy: Popup.CloseOnEscape
                    readonly property bool linked:
                        (typeof mqttDataBridge !== "undefined" && mqttDataBridge)
                        ? mqttDataBridge.connected : false
                    readonly property bool packageRestricted:
                        (typeof mqttDataBridge !== "undefined" && mqttDataBridge)
                        ? mqttDataBridge.packageBrokerGuardEnabled : false
                    readonly property bool brokerAuthorized:
                        (typeof mqttDataBridge !== "undefined" && mqttDataBridge)
                        ? mqttDataBridge.approvedBrokerConfigured : false

                    background: Rectangle {
                        color: tokens.pageSurfaceRaised
                        radius: 12
                        border.width: 1
                        border.color: tokens.colorBorder
                    }

                    contentItem: Column {
                        x: 16
                        y: 16
                        width: brokerSettingsDialog.availableWidth - 32
                        spacing: 10

                        Text {
                            text: "数据源连接"
                            color: tokens.pageTextPrimary
                            font.pixelSize: 15
                            font.bold: true
                        }
                        Text {
                            id: stateText
                            text: brokerSettingsDialog.linked ? "已连接 · 在线只读"
                                  : (brokerSettingsDialog.packageRestricted
                                     && !brokerSettingsDialog.brokerAuthorized)
                                    ? "正式包待环境绑定 · 禁止连接" : "离线（fail-closed）"
                            color: brokerSettingsDialog.linked
                                   ? tokens.pageSuccess : tokens.pageDangerSoft
                            font.pixelSize: 11
                            font.family: "Consolas"
                        }
                        Text {
                            text: brokerSettingsDialog.packageRestricted
                                  ? "Broker URL（受控环境绑定，不可手工覆盖）"
                                  : "Broker URL（开发/参考工程）"
                            color: tokens.pageTextMuted
                            font.pixelSize: 10
                        }
                        TextField {
                            id: brokerUrlField
                            objectName: "runtimeBrokerUrlField"
                            width: parent.width
                            height: 30
                            font.pixelSize: 11
                            font.family: "Consolas"
                            selectByMouse: true
                            readOnly: brokerSettingsDialog.packageRestricted
                            placeholderText: brokerSettingsDialog.packageRestricted
                                             ? "待环境绑定，禁止手工指定" : "tcp://localhost:1883"
                            text: (typeof mqttDataBridge !== "undefined" && mqttDataBridge)
                                  ? mqttDataBridge.brokerUrl : ""
                            onAccepted: {
                                if (typeof mqttDataBridge !== "undefined" && mqttDataBridge)
                                    mqttDataBridge.brokerUrl = brokerUrlField.text
                            }
                            onEditingFinished: {
                                if (typeof mqttDataBridge !== "undefined" && mqttDataBridge)
                                    mqttDataBridge.brokerUrl = brokerUrlField.text
                            }
                        }
                        Text {
                            text: brokerSettingsDialog.packageRestricted
                                  ? "正式运行包只接受已批准的 Broker 环境绑定；本入口不会绕过授权。"
                                  : "连接后仅展示在线只读数据；无样本时保持无数据，不生成模拟值。"
                            color: tokens.pageTextMuted
                            font.pixelSize: 10
                            wrapMode: Text.Wrap
                            width: parent.width
                        }
                        Row {
                            width: parent.width
                            spacing: 8
                            Button {
                                objectName: "runtimeBrokerConnectButton"
                                text: brokerSettingsDialog.linked ? "断开"
                                      : (brokerSettingsDialog.packageRestricted
                                         && !brokerSettingsDialog.brokerAuthorized)
                                        ? "待授权" : "连接 Broker"
                                enabled: brokerSettingsDialog.brokerAuthorized
                                font.pixelSize: 11
                                onClicked: {
                                    if (typeof mqttDataBridge === "undefined" || !mqttDataBridge)
                                        return
                                    if (!brokerSettingsDialog.linked)
                                        mqttDataBridge.connectToBroker()
                                    else
                                        mqttDataBridge.disconnectFromBroker()
                                }
                            }
                            Item { width: parent.width - 180; height: 1 }
                            Button {
                                text: "关闭"
                                font.pixelSize: 11
                                onClicked: brokerSettingsDialog.close()
                            }
                        }
                    }
                }
            }
        }

        // #1177 端到端：选择任意 .hy 工程文件（Designer 导出的 canonical 工程）。
        // 用户选定后交给 tryLoadProject 走 canonical 摄取链（fail-closed）。
        FileDialog {
            id: openProjectDialog
            title: "打开工程 (.hy)"
            nameFilters: ["Huayan 工程文件 (*.hy)"]
            fileMode: FileDialog.OpenFile
            onAccepted: tryLoadProject(selectedFile)
        }

        Component {
            id: errorPage

            RuntimeComponents.HyRuntimeErrorPage {
                // Root sizing is managed by StackView, not by anchors.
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
            return
        }
        // #1177 纵向贯通（RuntimePackage 接纳）：C++ 侧经 --package 已把包内 canonical 文档
        // 加载并注入 runtimeProjectDocument，此时没有 --project CLI 参数。窗口应直接进入 running
        // 渲染已加载工程（projectDocument 由 App 绑定），而不是停留在 welcome。
        var loadedState = (typeof runtimeProjectLoadState !== "undefined") ? runtimeProjectLoadState : ""
        if (loadedState === "canonical-project-loaded") {
            runtimeState = "running"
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
        property string selectedDiagnosticTag: allTagNames.length > 0 ? allTagNames[0] : ""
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
                const info = tagManager.getTagInfo(names[i])
                if (!info || Object.keys(info).length === 0) { unknownCount++; continue }
                // Canonical 三轴分类，不用 legacy int quality 与字符串比较（那样恒落 unknown）。
                const conn = (info.connectivity || "unknown").toString()
                const fresh = (info.freshness || "never-observed").toString()
                const sq = (info.sampleQuality || "unknown").toString()
                if (conn === "disconnected" || conn === "error") { offlineCount++; continue }
                if (fresh === "never-observed") { unknownCount++; continue }
                if (fresh === "stale") { staleCount++; continue }
                if (sq === "good") goodCount++
                else if (sq === "bad") badCount++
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
            border.color: tokens.pageTextMuted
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
                        color: tokens.pageTextPrimary
                        font.pixelSize: 14
                        font.bold: true
                    }
                    Item { width: parent.width - closeBtn.width - 8; height: 1 }
                    Text {
                        id: closeBtn
                        text: "✕"
                        color: tokens.pageAccentSoft
                        font.pixelSize: 14
                        MouseArea {
                            anchors.fill: parent
                            anchors.margins: -4
                            onClicked: runtimeWindow.diagnosticsVisible = false
                            cursorShape: Qt.PointingHandCursor
                        }
                    }
                }

                Rectangle { width: parent.width; height: 1; color: tokens.pageTextDim }

                // ── Runtime state ──
                Row {
                    width: parent.width; spacing: 8
                    Text { text: "Runtime:"; color: tokens.pageAccentSoft; font.pixelSize: 12 }
                    Item { width: 1; height: 1 }
                    Text {
                        text: runtimeWindow.runtimeState
                        color: runtimeState === "running" ? tokens.pageSuccessSoft
                             : runtimeState === "error" ? tokens.pageDanger : tokens.pageWarningSoft
                        font.pixelSize: 12; font.bold: true
                    }
                }

                // ── DataBridge ──
                Row {
                    width: parent.width; spacing: 8
                    Text { text: "DataBridge:"; color: tokens.pageAccentSoft; font.pixelSize: 12 }
                    Item { width: 1; height: 1 }
                    Text {
                        text: runtimeWindow.dataConnected ? "connected" : "disconnected"
                        color: runtimeWindow.dataConnected ? tokens.pageSuccessSoft : tokens.pageDanger
                        font.pixelSize: 12; font.bold: true
                    }
                }

                Rectangle { width: parent.width; height: 1; color: tokens.pageSurfacePanelRaised }

                // ── Tag stats ──
                Column {
                    width: parent.width; spacing: 4
                    Text { text: "Tags: " + diagnosticsOverlay.totalTags; color: tokens.pageTextPrimary; font.pixelSize: 12; font.bold: true }
                    Row {
                        width: parent.width; spacing: 4
                        Text { text: "Good"; color: tokens.pageSuccessSoft; font.pixelSize: 11 }
                        Text { text: diagnosticsOverlay.goodCount; color: tokens.pageTextPrimary; font.pixelSize: 11 }
                        Item { width: 1; height: 1 }
                        Text { text: "Stale"; color: tokens.pageWarningSoft; font.pixelSize: 11 }
                        Text { text: diagnosticsOverlay.staleCount; color: tokens.pageTextPrimary; font.pixelSize: 11 }
                    }
                    Row {
                        width: parent.width; spacing: 4
                        Text { text: "Bad"; color: tokens.pageDanger; font.pixelSize: 11 }
                        Text { text: diagnosticsOverlay.badCount; color: tokens.pageTextPrimary; font.pixelSize: 11 }
                        Item { width: 1; height: 1 }
                        Text { text: "Offline"; color: tokens.pageTextMutedAlt; font.pixelSize: 11 }
                        Text { text: diagnosticsOverlay.offlineCount; color: tokens.pageTextPrimary; font.pixelSize: 11 }
                    }
                    Text { text: "Unknown: " + diagnosticsOverlay.unknownCount; color: tokens.pageTextMuted; font.pixelSize: 11 }
                }

                Rectangle { width: parent.width; height: 1; color: tokens.pageSurfacePanelRaised }

                // ── Selected tag metadata (diagnostic mode only) ──
                Text {
                    text: "Tag metadata (diagnostic)"
                    color: tokens.pageAccentSoft
                    font.pixelSize: 11
                }
                ComboBox {
                    objectName: "runtimeDiagnosticTagSelector"
                    width: parent.width
                    model: diagnosticsOverlay.allTagNames
                    visible: diagnosticsOverlay.allTagNames.length > 0
                    onActivated: function(index) {
                        diagnosticsOverlay.selectedDiagnosticTag =
                            diagnosticsOverlay.allTagNames[index] || ""
                    }
                }
                RuntimeComponents.HyTagMetadataDisplay {
                    objectName: "runtimeDiagnosticTagMetadata"
                    width: parent.width
                    height: 168
                    visible: diagnosticsOverlay.selectedDiagnosticTag !== ""
                    dataBridge: typeof runtimeDataBridge !== "undefined" ? runtimeDataBridge : null
                    tagName: diagnosticsOverlay.selectedDiagnosticTag
                }

                // ── Binding stats ──
                Row {
                    width: parent.width; spacing: 8
                    Text { text: "Bindings:"; color: tokens.pageAccentSoft; font.pixelSize: 12 }
                    Item { width: 1; height: 1 }
                    Text { text: diagnosticsOverlay.bindingTotal; color: tokens.pageTextPrimary; font.pixelSize: 12; font.bold: true }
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
