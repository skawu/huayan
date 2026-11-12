pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../canvas"
import "../dialogs" as DesignerDialogs

RowLayout {
    id: root

    property var designerContext: null
    property bool hasProject: false
    property var templateModel: null
    property var pageModel: null
    property var layerModel: null
    property var assetModel: null
    property var libraryModel: null
    property var assetComponents: []
    property var assetKits: []

    property alias canvasViewportItem: canvasPanel.canvasViewportItem
    property alias canvasDropZoneItem: canvasPanel.canvasDropZoneItem
    property alias canvasItemsLayerItem: canvasPanel.canvasItemsLayerItem
    property alias canvasWidgetModel: canvasPanel.canvasWidgets

    // Device model editor
    property var deviceModelEditor: null

    // FB canvas controller
    property var fbCanvasController: null
    // 初始化资产组件：从 projectDocumentController.assetCatalog().components 消费（C++ 只读投影，ADR-HY-012）
    Component.onCompleted: {
        try {
            var snap = projectDocumentController.assetCatalog()
            if (snap && snap.components && snap.components.length > 0) {
                root.assetComponents = snap.components
            }
            if (snap && snap.kits && snap.kits.length > 0) {
                root.assetKits = snap.kits
            }
        } catch (e) {
            console.warn("[WorkspacePane] assetCatalog() failed, fallback:", e)
        }
    }

    spacing: 0

    HyLeftPanel {
        Layout.preferredWidth: root.designerContext.leftPanelVisible ? 324 : 58
        Layout.fillHeight: true
        activeSection: root.designerContext.activeSidebarSection
        panelExpanded: root.designerContext.leftPanelVisible
        accentColor: root.designerContext.accent
        accentSoftColor: root.designerContext.accentSoft
        panelColor: root.designerContext.panel
        borderColor: root.designerContext.border
        inkColor: root.designerContext.ink
        mutedInkColor: root.designerContext.mutedInk
        headingFontFamily: root.designerContext.headingFont
        bodyFontFamily: root.designerContext.bodyFont
        monoFontFamily: root.designerContext.monoFont
        templateModel: root.templateModel
        pageModel: root.pageModel
        layerModel: root.layerModel
        libraryModel: root.libraryModel
        assetModel: root.assetModel
        assetComponents: root.assetComponents
        assetKits: root.assetKits
        selectedTemplateKey: root.designerContext.selectedTemplateKey
        selectedTemplateLabel: root.designerContext.templateLabel(root.designerContext.selectedTemplateKey)
        selectedTemplateDescription: root.designerContext.templateMeta(root.designerContext.selectedTemplateKey).description
        selectedTemplateShortLabel: root.designerContext.templateMeta(root.designerContext.selectedTemplateKey).shortLabel
        currentPageIndex: root.designerContext.currentPageIndex
        currentPageTitle: root.designerContext.currentPageTitle
        currentPageTemplateKey: root.designerContext.currentPageTemplateKey
        currentPageTemplateLabel: root.designerContext.currentPageTemplateLabel
        selectedLibraryKind: root.designerContext.selectedLibraryKind
        selectedLibraryLabel: root.designerContext.selectedLibraryLabel
        selectedLibraryCategory: root.designerContext.selectedLibraryCategory
        selectedLibraryDetail: root.designerContext.selectedLibraryDetail
        selectedLibrarySourceType: root.designerContext.selectedLibrarySourceType
        selectedLibraryAssetFile: root.designerContext.selectedLibraryAssetFile
        selectedLibraryFill: root.designerContext.selectedLibraryFill
        selectedAssetIndex: root.designerContext.selectedAssetIndex
        selectedItem: root.designerContext.selectedItem
        projectTags: root.designerContext.projectTags
        canvasItemsLayer: root.canvasItemsLayerItem
        p0PresetConfigs: root.designerContext.p0PresetConfigs
        p0OverviewPresetConfigs: root.designerContext.p0OverviewPresetConfigs
        p0VideoPresetConfigs: root.designerContext.p0VideoPresetConfigs
        panelAltColor: root.designerContext.panelAlt
        panelSoftColor: root.designerContext.panelSoft
        highlightColor: root.designerContext.highlight
        // ── Project panel metadata bindings ──
        projectPanelName: root.designerContext.currentProjectName
        projectPanelAuthor: root.designerContext.currentProjectAuthor
        projectPanelVersion: root.designerContext.currentProjectVersion
        projectPanelDescription: root.designerContext.currentProjectDescription
        projectPanelCreated: root.designerContext.currentProjectCreated
        projectPanelModified: root.designerContext.currentProjectModified
        projectPanelThemeIndex: root.designerContext.themeIndex
        onSectionSelected: function(sectionKey) {
            root.designerContext.activeSidebarSection = sectionKey
            root.designerContext.leftPanelVisible = true
        }
        onTogglePanelRequested: root.designerContext.leftPanelVisible = !root.designerContext.leftPanelVisible
        onNewProjectRequested: root.designerContext.resetProject()
        onOpenProjectRequested: root.designerContext.openProject()
        onSaveProjectRequested: root.designerContext.saveProject()
        onSelectedTemplateKeyChangedByUser: function(templateKey) {
            root.designerContext.selectedTemplateKey = templateKey
        }
        onCreateTemplatePageRequested: root.designerContext.addPageFromTemplate(root.designerContext.selectedTemplateKey)
        onBuildOverviewStarterRequested: root.designerContext.buildOverviewP0StarterOnCurrentPage()
        onBuildVideoStarterRequested: root.designerContext.buildVideoP0StarterOnCurrentPage()
        onBuildOverviewAssemblyRequested: root.designerContext.buildOverviewP0AssemblyOnCurrentPage()
        onBuildVideoAssemblyRequested: root.designerContext.buildVideoP0AssemblyOnCurrentPage()
        onBuildProcessStarterRequested: root.designerContext.buildP0StarterOnCurrentPage()
        onBuildProcessAssemblyRequested: root.designerContext.buildP0AssemblyOnCurrentPage()
        onSelectLibraryEntry: function(kind, label, fill, category, detail, sourceType, assetFile) {
            root.designerContext.selectLibraryEntry(kind, label, fill, category, detail, sourceType, assetFile)
        }
        onInsertSelectedLibraryItem: root.designerContext.insertSelectedLibraryItem()
        onWidgetComponentDoubleClicked: function(widgetType, displayName, widgetInfo) {
            root.designerContext.insertWidgetComponent(widgetType, displayName, widgetInfo)
        }
        onKitDoubleClicked: function(kitInfo) {
            root.designerContext.insertWidgetKit(kitInfo)
        }
        onUpdatePresetConfig: function(presetKind, key, value) {
            root.designerContext.updatePresetConfig(presetKind, key, value)
        }
        onBuildVideoP0AssemblyOnCurrentPage: root.designerContext.buildVideoP0AssemblyOnCurrentPage()
        onRebuildOverviewP0AssemblyFromPresetDefaults: root.designerContext.rebuildOverviewP0AssemblyFromPresetDefaults()
        onRebuildP0AssemblyFromPresetDefaults: root.designerContext.rebuildP0AssemblyFromPresetDefaults()
        onSwitchPage: function(index) {
            root.designerContext.applyPageIndex(index)
        }
        onSelectCanvasItem: function(item, message) {
            root.designerContext.selectCanvasItem(item, message)
        }
        onAssetUrl: function(file) {
            return root.designerContext.assetUrl(file)
        }
        onProjectPanelNameChanged: function(name) {
            root.designerContext.currentProjectName = name
            root.designerContext.projectDirty = true
        }
        onProjectPanelAuthorChanged: function(author) {
            root.designerContext.currentProjectAuthor = author
            root.designerContext.projectDirty = true
        }
        onProjectPanelVersionChanged: function(version) {
            root.designerContext.currentProjectVersion = version
            root.designerContext.projectDirty = true
        }
        onProjectPanelDescriptionChanged: function(description) {
            root.designerContext.currentProjectDescription = description
            root.designerContext.projectDirty = true
        }
        onProjectPanelThemeIndexChanged: function(index) {
            root.designerContext.themeIndex = index
            root.designerContext.projectDirty = true
        }
    }

    // ── Center area: Canvas ↔ Device Model Editor ↔ FB Editor ──
    Item {
        Layout.fillWidth: true
        Layout.fillHeight: true

        // Canvas panel (normal page editing mode)
        ColumnLayout {
            anchors.fill: parent
            visible: root.designerContext.activeSidebarSection !== "deviceModel"
                     && root.designerContext.activeSidebarSection !== "fbEditor"
            spacing: 0

            HyMultiPageTabBar {
                id: pageTabBar
                Layout.fillWidth: true
                implicitHeight: 36
                panelColor: root.designerContext.panel
                panelAltColor: root.designerContext.panelAlt
                borderColor: root.designerContext.border
                highlightColor: root.designerContext.highlight
                inkColor: root.designerContext.ink
                mutedInkColor: root.designerContext.mutedInk
                bodyFontFamily: root.designerContext.bodyFont
                pageModel: root.pageModel
                currentIndex: root.designerContext.currentPageIndex

                onSwitchPageRequested: function(index) {
                    root.designerContext.switchPage(index)
                }
                onAddPageRequested: {
                    root.designerContext.addPage()
                }
                onRemovePageRequested: function(index) {
                    root.designerContext.showConfirmRemoveDialog()
                }
                onRenamePageRequested: function(index, newTitle) {
                    root.designerContext.renamePage(index, newTitle)
                }
                onMoveLeftRequested: function(index) {
                    root.designerContext.movePageLeft(index)
                }
                onMoveRightRequested: function(index) {
                    root.designerContext.movePageRight(index)
                }
            }

            HyCanvasPanel {
                id: canvasPanel
                Layout.fillWidth: true
                Layout.fillHeight: true

            hasProject: root.hasProject
            pageModel: root.pageModel
            currentPageIndex: root.designerContext.currentPageIndex
            currentPageTitle: root.designerContext.currentPageTitle
            currentPageTemplateLabel: root.designerContext.currentPageTemplateLabel
            currentPageBackgroundColor: root.designerContext.currentPageBackgroundColor
            selectedItemNodeLabel: root.designerContext.selectedItem ? root.designerContext.selectedItem.nodeLabel : ""
            currentTool: root.designerContext.currentTool
            selectedLibraryActive: root.designerContext.selectedLibraryKind.length > 0
            bottomPanelVisible: root.designerContext.bottomPanelVisible
            activeBottomPanel: root.designerContext.activeBottomPanel
            bottomPanelTitle: root.designerContext.bottomPanelTitle
            bottomPanelText: root.designerContext.bottomPanelText
            canvasZoom: root.designerContext.canvasZoom
            canvasPanX: root.designerContext.canvasPanX
            canvasPanY: root.designerContext.canvasPanY
            currentPageWidth: root.designerContext.currentPageWidth
            currentPageHeight: root.designerContext.currentPageHeight
            layerCount: root.layerModel ? root.layerModel.count : 0
            panelColor: root.designerContext.panel
            panelAltColor: root.designerContext.panelAlt
            panelSoftColor: root.designerContext.panelSoft
            borderColor: root.designerContext.border
            highlightColor: root.designerContext.highlight
            inkColor: root.designerContext.ink
            mutedInkColor: root.designerContext.mutedInk
            accentColor: root.designerContext.accent
            canvasTone: root.designerContext.canvasTone
            canvasGrid: root.designerContext.canvasGrid
            canvasFrame: root.designerContext.canvasFrame
            headingFontFamily: root.designerContext.headingFont
            bodyFontFamily: root.designerContext.bodyFont
            monoFontFamily: root.designerContext.monoFont
            onSwitchPage: function(index) { root.designerContext.switchPage(index) }
            onInsertRequested: root.designerContext.insertSelectedLibraryItem()
            onWidgetComponentDropped: function(widgetInfo, dropX, dropY) {
                root.designerContext.insertWidgetComponentAt(widgetInfo, dropX, dropY)
            }
            onToggleToolRequested: root.designerContext.currentTool = root.designerContext.currentTool === "select" ? "pan" : "select"
            onFitCanvasRequested: root.designerContext.fitCanvasToViewport()
            onResetCanvasRequested: root.designerContext.resetCanvasViewport()
            onToggleBottomPanelRequested: root.designerContext.bottomPanelVisible = !root.designerContext.bottomPanelVisible
            onZoomOutRequested: root.designerContext.canvasZoom = Math.max(25, root.designerContext.canvasZoom - 25)
            onZoomInRequested: root.designerContext.canvasZoom = Math.min(300, root.designerContext.canvasZoom + 25)
            onBringToFrontRequested: root.designerContext.moveSelectedInZ(1)
            onSendToBackRequested: root.designerContext.moveSelectedInZ(-1)
            onDuplicateRequested: root.designerContext.duplicateSelected()
            onDeleteRequested: root.designerContext.removeSelected()
        }

        // Device model editor panels
        ColumnLayout {
            Layout.fillWidth: true;
            Layout.fillHeight: true
            visible: root.designerContext.activeSidebarSection === "deviceModel"
            spacing: 6

            // ── Device model toolbar ──
            Row {
                spacing: 8
                Layout.fillWidth: true
                Layout.leftMargin: 8
                Layout.topMargin: 8

                Button {
                    text: "＋ 新建设备"
                    font.pixelSize: 12
                    font.family: root.bodyFont
                    palette.buttonText: root.inkColor
                    palette.button: root.panelSoftColor
                    onClicked: {
                        createDeviceDialog.open()
                    }
                }

                DesignerDialogs.HyCreateDeviceDialog {
                    id: createDeviceDialog
                    panelColor: root.designerContext.panel
                    panelAltColor: root.designerContext.panelAlt
                    borderColor: root.designerContext.border
                    highlightColor: root.designerContext.highlight
                    accentColor: root.designerContext.accent
                    inkColor: root.designerContext.ink
                    mutedInkColor: root.designerContext.mutedInk
                    headingFontFamily: root.designerContext.headingFont
                    bodyFontFamily: root.designerContext.bodyFont
                    onConfirmed: function(name, type) {
                        deviceModelEditor.createDevice(name, type)
                    }
                }
            }

            // ── Device summary list (populated from DeviceModel) ──
            Loader {
                active: root.deviceModelEditor && root.deviceModelEditor.hasDevice
                Layout.fillWidth: true
                Layout.leftMargin: 8
                Layout.rightMargin: 8
                sourceComponent: Rectangle {
                    width: parent ? parent.width : 0
                    height: 40
                    color: root.designerContext.panelAlt
                    radius: 6
                    border.width: 1
                    border.color: root.designerContext.border

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 12

                        ListView {
                            id: deviceListView
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            orientation: ListView.Horizontal
                            spacing: 16
                            model: root.deviceModelEditor ? root.deviceModelEditor.deviceList : []
                            clip: true

                            delegate: RowLayout {
                                required property var modelData
                                spacing: 16

                                Text {
                                    text: (modelData.name || "") + "  "
                                    color: root.designerContext.ink
                                    font.pixelSize: 12
                                    font.family: root.bodyFont
                                    font.bold: true
                                }
                                Text {
                                    text: "类型: " + (modelData.description || "—")
                                    color: root.designerContext.mutedInk
                                    font.pixelSize: 11
                                    font.family: root.bodyFont
                                }
                                Text {
                                    text: "资源: " + (modelData.resourceCount || 0)
                                    color: root.designerContext.accent
                                    font.pixelSize: 11
                                    font.family: root.bodyFont
        }
    }
}
                        }
                    }
                }
            }

            // Top row: device tree (left) + FB property panel (right)
            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 6

                HyDeviceTreePanel {
                    id: deviceTreePanel
                    Layout.preferredWidth: 260
                    Layout.fillHeight: true
                    controller: root.deviceModelEditor
                    panelColor: root.designerContext.panel
                    panelAltColor: root.designerContext.panelAlt
                    borderColor: root.designerContext.border
                    accentColor: root.designerContext.accent
                    inkColor: root.designerContext.ink
                    mutedInkColor: root.designerContext.mutedInk
                    highlightColor: root.designerContext.highlight
                    headingFontFamily: root.designerContext.headingFont
                    bodyFontFamily: root.designerContext.bodyFont
                }

                HyFBPropertyPanel {
                    id: fbPropertyPanel
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    controller: root.deviceModelEditor
                    selectedFBName: ""
                    panelColor: root.designerContext.panel
                    panelAltColor: root.designerContext.panelAlt
                    panelSoftColor: root.designerContext.panelSoft
                    borderColor: root.designerContext.border
                    accentColor: root.designerContext.accent
                    accentSoftColor: root.designerContext.accentSoft
                    inkColor: root.designerContext.ink
                    mutedInkColor: root.designerContext.mutedInk
                    highlightColor: root.designerContext.highlight
                    headingFontFamily: root.designerContext.headingFont
                    bodyFontFamily: root.designerContext.bodyFont
                    monoFontFamily: root.designerContext.monoFont
                }
            }

            // Bottom: validation errors
            HyValidationErrorPanel {
                id: validationPanel
                Layout.fillWidth: true
                Layout.preferredHeight: 180
                controller: root.deviceModelEditor
                validationErrors: root.deviceModelEditor ? root.deviceModelEditor.validationErrors() : []
                validationWarnings: root.deviceModelEditor ? root.deviceModelEditor.validationWarnings() : []
                validationInfos: root.deviceModelEditor ? root.deviceModelEditor.validationInfos() : []
                panelColor: root.designerContext.panel
                panelAltColor: root.designerContext.panelAlt
                panelSoftColor: root.designerContext.panelSoft
                borderColor: root.designerContext.border
                accentColor: root.designerContext.accent
                accentSoftColor: root.designerContext.accentSoft
                inkColor: root.designerContext.ink
                mutedInkColor: root.designerContext.mutedInk
                highlightColor: root.designerContext.highlight
                headingFontFamily: root.designerContext.headingFont
                bodyFontFamily: root.designerContext.bodyFont
            }
        }

        // FB Editor (function block canvas)
        ColumnLayout {
            anchors.fill: parent
            visible: root.designerContext.activeSidebarSection === "fbEditor"
            spacing: 6

            // ── FB Canvas 工具栏：网格控制 ──
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 36
                color: root.designerContext.panelAlt
                radius: 6
                border.width: 1
                border.color: root.designerContext.border

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    spacing: 8

                    Label {
                        text: "网格"
                        color: root.designerContext.mutedInk
                        font.pixelSize: 11
                        font.family: root.designerContext.bodyFont
                        font.bold: true
                    }

                    Button {
                        id: gridToggleBtn
                        implicitWidth: 28
                        implicitHeight: 24
                        checkable: true
                        checked: root.fbCanvasController ? root.fbCanvasController.gridVisible : fbCanvasItem.gridVisible
                        onClicked: {
                            if (root.fbCanvasController)
                                root.fbCanvasController.gridVisible = !root.fbCanvasController.gridVisible
                            else
                                fbCanvasItem.gridVisible = !fbCanvasItem.gridVisible
                        }

                        contentItem: Text {
                            text: "▦"
                            color: gridToggleBtn.checked ? root.designerContext.accent : root.designerContext.mutedInk
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            font.pixelSize: 14
                        }
                        background: Rectangle {
                            radius: 4
                            color: gridToggleBtn.hovered ? Qt.lighter(root.designerContext.panelSoft, 1.05) : "transparent"
                            border.width: gridToggleBtn.checked ? 1 : 0
                            border.color: root.designerContext.accent
                        }
                        ToolTip {
                            visible: gridToggleBtn.hovered
                            text: "显示/隐藏网格"
                            delay: 500
                        }
                    }

                    Label {
                        text: "吸附"
                        color: root.designerContext.mutedInk
                        font.pixelSize: 11
                        font.family: root.designerContext.bodyFont
                        font.bold: true
                    }

                    Button {
                        id: snapToggleBtn
                        implicitWidth: 28
                        implicitHeight: 24
                        checkable: true
                        checked: root.fbCanvasController ? root.fbCanvasController.snapToGridEnabled : fbCanvasItem.snapToGridEnabled
                        onClicked: {
                            if (root.fbCanvasController)
                                root.fbCanvasController.snapToGridEnabled = !root.fbCanvasController.snapToGridEnabled
                            else
                                fbCanvasItem.snapToGridEnabled = !fbCanvasItem.snapToGridEnabled
                        }

                        contentItem: Text {
                            text: "⊞"
                            color: snapToggleBtn.checked ? root.designerContext.accent : root.designerContext.mutedInk
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            font.pixelSize: 14
                        }
                        background: Rectangle {
                            radius: 4
                            color: snapToggleBtn.hovered ? Qt.lighter(root.designerContext.panelSoft, 1.05) : "transparent"
                            border.width: snapToggleBtn.checked ? 1 : 0
                            border.color: root.designerContext.accent
                        }
                        ToolTip {
                            visible: snapToggleBtn.hovered
                            text: "启用/禁用吸附"
                            delay: 500
                        }
                    }

                    Item { Layout.fillWidth: true }

                    Label {
                        text: "间距"
                        color: root.designerContext.mutedInk
                        font.pixelSize: 11
                        font.family: root.designerContext.bodyFont
                        font.bold: true
                    }

                    SpinBox {
                        id: gridSizeSpinBox
                        implicitWidth: 64
                        implicitHeight: 24
                        from: 4
                        to: 100
                        stepSize: 4
                        value: root.fbCanvasController ? root.fbCanvasController.gridSize : fbCanvasItem.gridSize
                        onValueChanged: {
                            if (root.fbCanvasController)
                                root.fbCanvasController.gridSize = value
                            else
                                fbCanvasItem.gridSize = value
                        }
                        editable: true

                        contentItem: Text {
                            text: gridSizeSpinBox.textFromValue(gridSizeSpinBox.value, gridSizeSpinBox.locale)
                            color: root.designerContext.ink
                            font.pixelSize: 11
                            font.family: root.designerContext.bodyFont
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        background: Rectangle {
                            radius: 4
                            color: root.designerContext.panelColor
                            border.width: 1
                            border.color: root.designerContext.border
                        }
                    }

                    Label {
                        text: "px"
                        color: root.designerContext.mutedInk
                        font.pixelSize: 11
                        font.family: root.designerContext.bodyFont
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 6

                // FB component library panel (left side)
                HyFBComponentLibPanel {
                    id: fbComponentLibPanel
                    Layout.preferredWidth: 260
                    Layout.fillHeight: true
                    controller: root.fbCanvasController
                    panelColor: root.designerContext.panel
                    panelAltColor: root.designerContext.panelAlt
                    panelSoftColor: root.designerContext.panelSoft
                    borderColor: root.designerContext.border
                    accentColor: root.designerContext.accent
                    accentSoftColor: root.designerContext.accentSoft
                    inkColor: root.designerContext.ink
                    mutedInkColor: root.designerContext.mutedInk
                    highlightColor: root.designerContext.highlight
                    headingFont: root.designerContext.headingFont
                    bodyFont: root.designerContext.bodyFont
                    monoFont: root.designerContext.monoFont
                }

                // FB canvas (center)
                HyFBCanvasItem {
                    id: fbCanvasItem
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    controller: root.fbCanvasController
                    gridSize: root.fbCanvasController ? root.fbCanvasController.gridSize : 20
                    gridVisible: root.fbCanvasController ? root.fbCanvasController.gridVisible : true
                    snapToGridEnabled: root.fbCanvasController ? root.fbCanvasController.snapToGridEnabled : true
                    panelColor: root.designerContext.panel
                    panelSoftColor: root.designerContext.panelSoft
                    borderColor: root.designerContext.border
                    accentColor: root.designerContext.accent
                    inkColor: root.designerContext.ink
                    mutedInkColor: root.designerContext.mutedInk
                    selectionColor: root.designerContext.highlight
                    headingFont: root.designerContext.headingFont
                    bodyFont: root.designerContext.bodyFont
                    monoFont: root.designerContext.monoFont
                }

                // FB property panel (right side) — visible when an FB is selected on canvas
                HyFBPropertyPanel {
                    id: fbEditorFbPropertyPanel
                    Layout.preferredWidth: 324
                    Layout.fillHeight: true
                    visible: fbCanvasItem.selectedFBIndex >= 0
                    controller: root.deviceModelEditor
                    selectedFBName: fbCanvasItem.selectedFBIndex >= 0 && fbCanvasItem.selectedFBIndex < fbCanvasItem.fbModel.length
                        ? fbCanvasItem.fbModel[fbCanvasItem.selectedFBIndex].fbName : ""
                    selectedFBEventInputs: fbCanvasItem.selectedFBIndex >= 0 && fbCanvasItem.selectedFBIndex < fbCanvasItem.fbModel.length
                        ? fbCanvasItem.fbModel[fbCanvasItem.selectedFBIndex].eventInputs : []
                    selectedFBEventOutputs: fbCanvasItem.selectedFBIndex >= 0 && fbCanvasItem.selectedFBIndex < fbCanvasItem.fbModel.length
                        ? fbCanvasItem.fbModel[fbCanvasItem.selectedFBIndex].eventOutputs : []
                    selectedFBDataInputs: fbCanvasItem.selectedFBIndex >= 0 && fbCanvasItem.selectedFBIndex < fbCanvasItem.fbModel.length
                        ? fbCanvasItem.fbModel[fbCanvasItem.selectedFBIndex].dataInputs : []
                    selectedFBDataOutputs: fbCanvasItem.selectedFBIndex >= 0 && fbCanvasItem.selectedFBIndex < fbCanvasItem.fbModel.length
                        ? fbCanvasItem.fbModel[fbCanvasItem.selectedFBIndex].dataOutputs : []
                    panelColor: root.designerContext.panel
                    panelAltColor: root.designerContext.panelAlt
                    panelSoftColor: root.designerContext.panelSoft
                    borderColor: root.designerContext.border
                    accentColor: root.designerContext.accent
                    accentSoftColor: root.designerContext.accentSoft
                    inkColor: root.designerContext.ink
                    mutedInkColor: root.designerContext.mutedInk
                    highlightColor: root.designerContext.highlight
                    headingFontFamily: root.designerContext.headingFont
                    bodyFontFamily: root.designerContext.bodyFont
                    monoFontFamily: root.designerContext.monoFont
                }
            }

            // Validation errors (bottom)
            HyValidationErrorPanel {
                id: fbEditorValidationPanel
                Layout.fillWidth: true
                Layout.preferredHeight: 180
                controller: root.deviceModelEditor
                validationErrors: root.deviceModelEditor ? root.deviceModelEditor.validationErrors() : []
                validationWarnings: root.deviceModelEditor ? root.deviceModelEditor.validationWarnings() : []
                validationInfos: root.deviceModelEditor ? root.deviceModelEditor.validationInfos() : []
                panelColor: root.designerContext.panel
                panelAltColor: root.designerContext.panelAlt
                panelSoftColor: root.designerContext.panelSoft
                borderColor: root.designerContext.border
                accentColor: root.designerContext.accent
                accentSoftColor: root.designerContext.accentSoft
                inkColor: root.designerContext.ink
                mutedInkColor: root.designerContext.mutedInk
                highlightColor: root.designerContext.highlight
                headingFontFamily: root.designerContext.headingFont
                bodyFontFamily: root.designerContext.bodyFont
            }
        }
    }

    HyInspectorPanel {
        Layout.preferredWidth: root.designerContext.rightPanelVisible ? 324 : 58
        Layout.fillHeight: true
        panelVisible: root.designerContext.rightPanelVisible
        hasProject: root.hasProject
        currentProjectName: root.designerContext.currentProjectName
        currentProjectAuthor: root.designerContext.currentProjectAuthor
        currentProjectDescription: root.designerContext.currentProjectDescription
        currentProjectVersion: root.designerContext.currentProjectVersion
        currentProjectCreated: root.designerContext.currentProjectCreated
        currentProjectModified: root.designerContext.currentProjectModified
        themeIndex: root.designerContext.themeIndex
        projectTags: root.designerContext.projectTags
        selectedProjectTagIndex: root.designerContext.selectedProjectTagIndex
        projectTagDataTypes: root.designerContext.projectTagDataTypes
        currentPageTemplateLabel: root.designerContext.currentPageTemplateLabel
        selectedItem: root.designerContext.selectedItem
        selectedComponentMetadata: root.designerContext.selectedComponentMetadata
        selectedEditableMetadataFields: root.designerContext.selectedEditableMetadataFields
        bindingPropertyOptions: root.designerContext.inspectorBindingPropertyOptions
        bindingProperty: root.designerContext.inspectorBindingProperty
        bindingTag: root.designerContext.inspectorBindingTag
        bindingSourcePath: root.designerContext.inspectorBindingSourcePath
        bindingFallback: root.designerContext.inspectorBindingFallback
        bindingTransformExpression: root.designerContext.inspectorBindingTransformExpression
        bindingEnabled: root.designerContext.inspectorBindingEnabled
        actionTriggerOptions: root.designerContext.inspectorActionTriggerOptions
        actionTrigger: root.designerContext.inspectorActionTrigger
        actionType: root.designerContext.inspectorActionType
        actionTarget: root.designerContext.inspectorActionTarget
        actionProperty: root.designerContext.inspectorActionProperty
        actionValue: root.designerContext.inspectorActionValue
        panelColor: root.designerContext.panel
        panelAltColor: root.designerContext.panelAlt
        panelSoftColor: root.designerContext.panelSoft
        borderColor: root.designerContext.border
        highlightColor: root.designerContext.highlight
        inkColor: root.designerContext.ink
        mutedInkColor: root.designerContext.mutedInk
        accentColor: root.designerContext.accent
        headingFontFamily: root.designerContext.headingFont
        bodyFontFamily: root.designerContext.bodyFont
        onHideRequested: root.designerContext.rightPanelVisible = false
        onProjectNameChangedByUser: function(name) {
            root.designerContext.currentProjectName = name
            root.designerContext.projectDirty = true
        }
        onThemeSelectionChangedByUser: function(index) { root.designerContext.themeIndex = index }
        onAddProjectTag: root.designerContext.addProjectTag()
        onRemoveSelectedProjectTag: root.designerContext.removeSelectedProjectTag()
        onUpdateSelectedProjectTag: function(fieldName, fieldValue) { root.designerContext.updateSelectedProjectTag(fieldName, fieldValue) }
        onUpdateSelectedMetadataProperty: function(fieldName, fieldType, rawValue, fallbackValue) { root.designerContext.updateSelectedMetadataProperty(fieldName, fieldType, rawValue, fallbackValue) }
        onSelectedItemLabelChanged: function(label) {
            if (root.designerContext.selectedItem && label.length > 0) {
                var oldLabel = root.designerContext.selectedItem.nodeLabel
                root.designerContext.selectedItem.nodeLabel = label
                root.designerContext.selectedItem.syncLayer()
                root.designerContext.projectDirty = true
                root.designerContext._pushUndoEntry({
                    type: "label",
                    nodeId: root.designerContext.selectedItem.nodeId,
                    oldLabel: oldLabel,
                    newLabel: label
                })
            }
        }
        onBindingPropertyChangedByUser: function(propertyName) { root.designerContext.setInspectorBindingProperty(propertyName) }
        onBindingTagChangedByUser: function(tagName) { root.designerContext.inspectorBindingTag = tagName }
        onBindingSourcePathChangedByUser: function(sourcePath) { root.designerContext.inspectorBindingSourcePath = sourcePath }
        onBindingFallbackChangedByUser: function(fallbackValue) { root.designerContext.inspectorBindingFallback = fallbackValue }
        onBindingTransformExpressionChangedByUser: function(expr) { root.designerContext.inspectorBindingTransformExpression = expr }
        onBindingEnabledChangedByUser: function(checked) { root.designerContext.inspectorBindingEnabled = checked }
        onApplyBindingRequested: root.designerContext.applyInspectorBinding()
        onRemoveBindingRequested: function(propertyName) { root.designerContext.removeInspectorBinding(propertyName) }
        onClearBindingEditorRequested: root.designerContext.clearInspectorBindingEditor()
        onActionTriggerChangedByUser: function(triggerName) { root.designerContext.setInspectorActionTrigger(triggerName) }
        onActionTypeChangedByUser: function(actionType) { root.designerContext.inspectorActionType = actionType }
        onActionTargetChangedByUser: function(targetId) { root.designerContext.inspectorActionTarget = targetId }
        onActionPropertyChangedByUser: function(propertyName) { root.designerContext.inspectorActionProperty = propertyName }
        onActionValueChangedByUser: function(valueText) { root.designerContext.inspectorActionValue = valueText }
        onApplyActionRequested: root.designerContext.applyInspectorAction()
        onRemoveActionRequested: function(triggerName) { root.designerContext.removeInspectorAction(triggerName) }
        onClearActionEditorRequested: root.designerContext.clearInspectorActionEditor()
        }

        // ── Tree selection → panel wiring ──
        Connections {
            target: deviceModelEditor
            function onTreeSelectionChanged(itemName, itemType) {
                // itemType: 0=device, 1=resource, 2=fbnetwork, 3=functionblock

                if (itemType === 3 && itemName) {
                    // FunctionBlock selected - populate HyFBPropertyPanel
                    fbPropertyPanel.selectedFBName = itemName
                    var typeInfo = deviceModelEditor.selectedFBTypeInfo
                    fbPropertyPanel.selectedFBEventInputs = typeInfo.eventInputs || []
                    fbPropertyPanel.selectedFBEventOutputs = typeInfo.eventOutputs || []
                    fbPropertyPanel.selectedFBDataInputs = typeInfo.dataInputs || []
                    fbPropertyPanel.selectedFBDataOutputs = typeInfo.dataOutputs || []
                } else if (itemType === 2) {
                    // FBNetwork selected - load FBs into HyFBCanvasItem
                    var networkData = deviceModelEditor.selectedFBNetworkData
                    fbCanvasItem.loadFromData(networkData.functionBlocks || [], networkData.connections || [])
                    // Clear HyFBPropertyPanel since no FB is selected
                    fbPropertyPanel.selectedFBName = ""
                    fbPropertyPanel.selectedFBEventInputs = []
                    fbPropertyPanel.selectedFBEventOutputs = []
                    fbPropertyPanel.selectedFBDataInputs = []
                    fbPropertyPanel.selectedFBDataOutputs = []
                } else {
                    // Device or Resource selected - clear panels
                    fbPropertyPanel.selectedFBName = ""
                    fbPropertyPanel.selectedFBEventInputs = []
                    fbPropertyPanel.selectedFBEventOutputs = []
                    fbPropertyPanel.selectedFBDataInputs = []
                    fbPropertyPanel.selectedFBDataOutputs = []
                }
            }
        }
    }
