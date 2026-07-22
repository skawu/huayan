pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components" as DesignerComponents

Rectangle {
    id: leftPanel
    Layout.preferredWidth: panelExpanded ? 324 : 58
    Layout.fillHeight: true
    color: panelColor
    border.width: 1
    border.color: borderColor

    property string activeSection: "project"
    property bool panelExpanded: true
    property string libraryTab: "templates"
    property color accentColor: "#2563eb"
    property color accentSoftColor: "#172554"
    property color panelColor: "#101a26"
    property color borderColor: "#23425f"
    property color inkColor: "#e6f0fb"
    property color mutedInkColor: "#8da5bf"
    property string headingFontFamily: "Segoe UI"
    property string bodyFontFamily: "Segoe UI"
    property string monoFontFamily: "Cascadia Mono"

    signal sectionSelected(string sectionKey)
    signal togglePanelRequested
    signal widgetComponentDoubleClicked(string widgetType, string displayName, var widgetInfo)

    // ── 组件库面板弹出（用于拖放源，非 section）──
    property Item componentLibraryHost: null

    RowLayout {
        anchors.fill: parent
        spacing: 0

        DesignerComponents.DesignerSideNavPanel {
            Layout.preferredWidth: 58
            Layout.fillHeight: true
            activeSection: leftPanel.activeSection
            panelExpanded: leftPanel.panelExpanded
            accentColor: leftPanel.accentColor
            accentSoftColor: leftPanel.accentSoftColor
            panelColor: leftPanel.panelColor
            borderColor: leftPanel.borderColor
            inkColor: leftPanel.inkColor
            mutedInkColor: leftPanel.mutedInkColor
            headingFontFamily: leftPanel.headingFontFamily
            onSectionSelected: function(sectionKey) {
                leftPanel.activeSection = sectionKey
                leftPanel.panelExpanded = true
                leftPanel.sectionSelected(sectionKey)
            }
            onTogglePanelRequested: leftPanel.togglePanelRequested()
        }

        Rectangle {
            visible: leftPanel.panelExpanded
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: leftPanel.panelColor
            border.width: 1
            border.color: leftPanel.borderColor

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Image {
                        source: sidebarSectionIcon()
                        visible: source.toString().length > 0
                        sourceSize.width: 22
                        sourceSize.height: 22
                        fillMode: Image.PreserveAspectFit
                        Layout.preferredWidth: 22
                        Layout.preferredHeight: 22
                        Layout.alignment: Qt.AlignVCenter
                    }

                    Label {
                        id: sectionTitle
                        text: sidebarSectionTitle()
                        font.pixelSize: 16
                        font.bold: true
                        color: leftPanel.inkColor
                        font.family: leftPanel.headingFontFamily
                        Layout.fillWidth: true
                    }
                }

                Label {
                    text: sidebarSectionDescription()
                    wrapMode: Text.WordWrap
                    color: leftPanel.mutedInkColor
                    Layout.fillWidth: true
                    font.pixelSize: 10
                    font.family: leftPanel.bodyFontFamily
                }

                Item {
                    visible: leftPanel.activeSection === "project"
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 10

                        RowLayout {
                            Layout.fillWidth: true
                            Button {
                                text: "New"
                                Layout.fillWidth: true
                                onClicked: newProjectRequested()
                            }
                            Button {
                                text: "Open"
                                Layout.fillWidth: true
                                onClicked: openProjectRequested()
                            }
                            Button {
                                text: "Save"
                                Layout.fillWidth: true
                                onClicked: saveProjectRequested()
                            }
                        }

                        DesignerComponents.DesignerProjectPanel {
                            currentProjectName: projectPanelName
                            currentProjectAuthor: projectPanelAuthor
                            currentProjectVersion: projectPanelVersion
                            currentProjectDescription: projectPanelDescription
                            currentProjectCreated: projectPanelCreated
                            currentProjectModified: projectPanelModified
                            themeIndex: projectPanelThemeIndex
                            projectTags: []
                            selectedProjectTagIndex: -1
                            projectTagDataTypes: ["bool", "int", "double", "string"]
                            currentPageTemplateLabel: currentPageTemplateLabel
                            panelColor: leftPanel.panelColor
                            panelAltColor: panelAltColor
                            panelSoftColor: panelSoftColor
                            borderColor: leftPanel.borderColor
                            highlightColor: highlightColor
                            inkColor: leftPanel.inkColor
                            mutedInkColor: leftPanel.mutedInkColor
                            accentColor: leftPanel.accentColor
                            headingFontFamily: leftPanel.headingFontFamily
                            bodyFontFamily: leftPanel.bodyFontFamily
                            onCurrentProjectNameChanged: projectPanelName = projectPanel.currentProjectName
                            onCurrentProjectAuthorChanged: projectPanelAuthor = projectPanel.currentProjectAuthor
                            onCurrentProjectVersionChanged: projectPanelVersion = projectPanel.currentProjectVersion
                            onCurrentProjectDescriptionChanged: projectPanelDescription = projectPanel.currentProjectDescription
                            onThemeIndexChanged: projectPanelThemeIndex = projectPanel.themeIndex
                            onAddProjectTag: { /* frozen in PR-B */ }
                            onRemoveSelectedProjectTag: { /* frozen in PR-B */ }
                            onUpdateSelectedProjectTag: { /* frozen in PR-B */ }
                        }

                        DesignerComponents.DesignerTemplateEntryPanel {
                            templateModel: templateModel
                            selectedTemplateKey: selectedTemplateKey
                            selectedTemplateLabel: selectedTemplateLabel
                            selectedTemplateDescription: selectedTemplateDescription
                            selectedTemplateShortLabel: selectedTemplateShortLabel
                            panelAltColor: panelAltColor
                            panelColor: leftPanel.panelColor
                            panelSoftColor: panelSoftColor
                            borderColor: leftPanel.borderColor
                            highlightColor: highlightColor
                            inkColor: leftPanel.inkColor
                            mutedInkColor: leftPanel.mutedInkColor
                            headingFontFamily: leftPanel.headingFontFamily
                            bodyFontFamily: leftPanel.bodyFontFamily
                            onSelectedTemplateKeyChangedByUser: function(templateKey) {
                                selectedTemplateKeyChangedByUser(templateKey)
                            }
                            onCreateTemplatePageRequested: createTemplatePageRequested()
                            onBuildOverviewStarterRequested: buildOverviewStarterRequested()
                            onBuildVideoStarterRequested: buildVideoStarterRequested()
                            onBuildOverviewAssemblyRequested: buildOverviewAssemblyRequested()
                            onBuildVideoAssemblyRequested: buildVideoAssemblyRequested()
                            onBuildProcessStarterRequested: buildProcessStarterRequested()
                            onBuildProcessAssemblyRequested: buildProcessAssemblyRequested()
                        }

                        Repeater {
                            model: pageModel
                            delegate: Rectangle {
                                required property int index
                                required property string pageName
                                required property string templateName
                                Layout.fillWidth: true
                                implicitHeight: 46
                                radius: 10
                                color: index === currentPageIndex ? Qt.darker(leftPanel.accentSoftColor, 1.03) : panelAltColor
                                border.width: 1
                                border.color: index === currentPageIndex ? leftPanel.accentColor : leftPanel.borderColor

                                Column {
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.leftMargin: 12
                                    anchors.rightMargin: 12
                                    spacing: 2

                                    Text {
                                        text: pageName
                                        color: leftPanel.inkColor
                                        font.pixelSize: 12
                                        font.family: leftPanel.bodyFontFamily
                                    }

                                    Text {
                                        text: templateName
                                        color: leftPanel.mutedInkColor
                                        font.pixelSize: 10
                                        font.family: leftPanel.bodyFontFamily
                                    }
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: switchPage(index)
                                }
                            }
                        }
                    }
                }

                Item {
                    visible: leftPanel.activeSection === "library"
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 8

                        // ── 库分类标签页 ──
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 4

                            Repeater {
                                model: [
                                    { key: "templates", label: "模板" },
                                    { key: "components", label: "组件" }
                                ]

                                delegate: Rectangle {
                                    required property var modelData
                                    implicitWidth: tabLabel.implicitWidth + 16
                                    implicitHeight: 26
                                    radius: 6
                                    color: leftPanel.libraryTab === modelData.key ? leftPanel.accentSoftColor : "transparent"
                                    border.width: 1
                                    border.color: leftPanel.libraryTab === modelData.key ? leftPanel.accentColor : leftPanel.borderColor

                                    Text {
                                        id: tabLabel
                                        anchors.centerIn: parent
                                        text: modelData.label
                                        color: leftPanel.libraryTab === modelData.key ? leftPanel.accentColor : leftPanel.mutedInkColor
                                        font.pixelSize: 11
                                        font.family: leftPanel.headingFontFamily
                                        font.bold: leftPanel.libraryTab === modelData.key
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: leftPanel.libraryTab = modelData.key
                                    }
                                }
                            }

                            Item { Layout.fillWidth: true }
                        }

                        // ── 模板库面板 ──
                        DesignerComponents.DesignerLibraryPanel {
                            visible: leftPanel.libraryTab === "templates"
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            libraryModel: libraryModel
                            assetModel: assetModel
                            selectedLibraryKind: selectedLibraryKind
                            selectedLibraryLabel: selectedLibraryLabel
                            selectedLibraryCategory: selectedLibraryCategory
                            selectedLibraryDetail: selectedLibraryDetail
                            selectedLibrarySourceType: selectedLibrarySourceType
                            selectedLibraryAssetFile: selectedLibraryAssetFile
                            selectedLibraryFill: selectedLibraryFill
                            currentPageTemplateKey: currentPageTemplateKey
                            currentPageTemplateLabel: currentPageTemplateLabel
                            p0PresetConfigs: p0PresetConfigs
                            p0OverviewPresetConfigs: p0OverviewPresetConfigs
                            p0VideoPresetConfigs: p0VideoPresetConfigs
                            selectedAssetIndex: selectedAssetIndex
                            panelColor: leftPanel.panelColor
                            panelAltColor: panelAltColor
                            panelSoftColor: panelSoftColor
                            borderColor: leftPanel.borderColor
                            highlightColor: highlightColor
                            accentColor: leftPanel.accentColor
                            accentSoftColor: leftPanel.accentSoftColor
                            inkColor: leftPanel.inkColor
                            mutedInkColor: leftPanel.mutedInkColor
                            headingFontFamily: leftPanel.headingFontFamily
                            bodyFontFamily: leftPanel.bodyFontFamily
                            monoFontFamily: leftPanel.monoFontFamily
                            onSelectLibraryEntry: function(kind, label, fill, category, detail, sourceType, assetFile) {
                                selectLibraryEntry(kind, label, fill, category, detail, sourceType, assetFile)
                            }
                            onInsertSelectedLibraryItem: insertSelectedLibraryItem()
                            onUpdatePresetConfig: function(presetKind, key, value) {
                                updatePresetConfig(presetKind, key, value)
                            }
                            onBuildVideoP0AssemblyOnCurrentPage: buildVideoP0AssemblyOnCurrentPage()
                            onRebuildOverviewP0AssemblyFromPresetDefaults: rebuildOverviewP0AssemblyFromPresetDefaults()
                            onRebuildP0AssemblyFromPresetDefaults: rebuildP0AssemblyFromPresetDefaults()
                        }

                        // ── 组件面板 ──
                        DesignerComponents.DesignerComponentPalette {
                            id: componentPalette
                            visible: leftPanel.libraryTab === "components"
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            panelColor: leftPanel.panelColor
                            panelAltColor: panelAltColor
                            panelSoftColor: panelSoftColor
                            borderColor: leftPanel.borderColor
                            accentColor: leftPanel.accentColor
                            accentSoftColor: leftPanel.accentSoftColor
                            inkColor: leftPanel.inkColor
                            mutedInkColor: leftPanel.mutedInkColor
                            highlightColor: leftPanel.highlightColor
                            headingFont: leftPanel.headingFontFamily
                            bodyFont: leftPanel.bodyFontFamily
                            monoFont: leftPanel.monoFontFamily

                            onDoubleClicked: function(widgetType, displayName) {
                                leftPanel.widgetComponentDoubleClicked(widgetType, displayName)
                            }
                        }
                    }
                }

                // ── 组件库面板（独立 section）──
                Item {
                    id: componentLibrarySection
                    visible: leftPanel.activeSection === "components"
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    ComponentLibraryPanel {
                        anchors.fill: parent
                        panelColor: leftPanel.panelColor
                        panelAltColor: panelAltColor
                        panelSoftColor: panelSoftColor
                        borderColor: leftPanel.borderColor
                        accentColor: leftPanel.accentColor
                        accentSoftColor: leftPanel.accentSoftColor
                        inkColor: leftPanel.inkColor
                        mutedInkColor: leftPanel.mutedInkColor
                        highlightColor: leftPanel.highlightColor
                        headingFont: leftPanel.headingFontFamily
                        bodyFont: leftPanel.bodyFontFamily
                        monoFont: leftPanel.monoFontFamily
                        assetComponents: leftPanel.assetComponents

                        onDoubleClicked: function(widgetType, displayName, widgetInfo) {
                            leftPanel.widgetComponentDoubleClicked(widgetType, displayName, widgetInfo)
                        }
                    }
                }

                Item {
                    visible: leftPanel.activeSection === "layers"
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    ListView {
                        anchors.fill: parent
                        model: layerModel
                        spacing: 8
                        clip: true

                        delegate: Rectangle {
                            required property string nodeId
                            required property string title
                            required property string kind
                            required property int xPos
                            required property int yPos
                            required property int zPos
                            required property bool isLocked
                            required property bool isVisible

                            width: ListView.view.width
                            height: 54
                            radius: 10
                            color: selectedItem && selectedItem.nodeId === nodeId ? Qt.darker(leftPanel.accentSoftColor, 1.03) : panelAltColor
                            border.width: 1
                            border.color: selectedItem && selectedItem.nodeId === nodeId ? leftPanel.accentColor : leftPanel.borderColor

                            Column {
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 4
                                Text { text: title; color: leftPanel.inkColor; font.pixelSize: 12; font.bold: true; font.family: leftPanel.headingFontFamily }
                                Text { text: kind + "  |  " + xPos + ", " + yPos + "  |  z:" + zPos + (isLocked ? "  |  lock" : "") + (!isVisible ? "  |  hidden" : ""); color: leftPanel.mutedInkColor; font.pixelSize: 10; font.family: leftPanel.bodyFontFamily }
                            }

                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    for (var i = 0; i < canvasItemsLayer.children.length; ++i) {
                                        var child = canvasItemsLayer.children[i]
                                        if (child.nodeId === nodeId) {
                                            selectCanvasItem(child, "Selected " + child.nodeLabel + " from Layers")
                                            break
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                Item {
                    visible: leftPanel.activeSection === "resources"
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 8

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 74
                            radius: 10
                            color: panelAltColor
                            border.width: 1
                            border.color: leftPanel.borderColor

                            Column {
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 4
                                Text { text: "Asset Browser"; color: leftPanel.inkColor; font.pixelSize: 13; font.bold: true; font.family: leftPanel.headingFontFamily }
                                Text { text: assetModel.count + " runtime SVG assets indexed for industrial pages"; color: leftPanel.mutedInkColor; font.pixelSize: 11; font.family: leftPanel.bodyFontFamily }
                            }
                        }

                        ScrollView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true

                            ColumnLayout {
                                width: parent.width
                                spacing: 8

                                Repeater {
                                    model: assetModel

                                    delegate: Rectangle {
                                        required property int index
                                        required property string category
                                        required property string name
                                        required property string file
                                        required property color fill
                                        required property string detail
                                        Layout.fillWidth: true
                                        implicitHeight: 68
                                        radius: 10
                                        color: selectedAssetIndex === index ? Qt.darker(leftPanel.accentSoftColor, 1.03) : panelAltColor
                                        border.width: 1
                                        border.color: selectedAssetIndex === index ? leftPanel.accentColor : leftPanel.borderColor

                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.margins: 10
                                            spacing: 10

                                            Rectangle {
                                                Layout.preferredWidth: 42
                                                Layout.preferredHeight: 42
                                                radius: 10
                                                color: leftPanel.panelColor
                                                border.width: 1
                                                border.color: leftPanel.borderColor

                                                Image {
                                                    anchors.centerIn: parent
                                                    width: 22
                                                    height: 22
                                                    fillMode: Image.PreserveAspectFit
                                                    source: assetUrl(file)
                                                }
                                            }

                                            ColumnLayout {
                                                Layout.fillWidth: true
                                                spacing: 2
                                                Text { text: name; color: leftPanel.inkColor; font.pixelSize: 12; font.bold: true; font.family: leftPanel.headingFontFamily }
                                                Text { text: category; color: leftPanel.accentColor; font.pixelSize: 10; font.family: leftPanel.bodyFontFamily }
                                                Text { text: detail; color: leftPanel.mutedInkColor; font.pixelSize: 10; font.family: leftPanel.bodyFontFamily; wrapMode: Text.WordWrap; Layout.fillWidth: true }
                                            }

                                            Button {
                                                text: "Insert"
                                                implicitWidth: 64
                                                onClicked: {
                                                    selectedAssetIndex = index
                                                    selectLibraryEntry("AssetIcon", name, fill, category, detail, "asset", file)
                                                    insertSelectedLibraryItem()
                                                }
                                            }
                                        }

                                        MouseArea {
                                            anchors.fill: parent
                                            acceptedButtons: Qt.LeftButton
                                            onClicked: {
                                                selectedAssetIndex = index
                                                selectLibraryEntry("AssetIcon", name, fill, category, detail, "asset", file)
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 56
                            radius: 10
                            color: panelAltColor
                            border.width: 1
                            border.color: leftPanel.borderColor

                            Column {
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 4
                                Text { text: "Project Tags"; color: leftPanel.inkColor; font.pixelSize: 12; font.bold: true; font.family: leftPanel.headingFontFamily }
                                Text { text: projectTags.length + " tags remain available for runtime and future editors. PR-K keeps them frozen."; color: leftPanel.mutedInkColor; font.pixelSize: 10; font.family: leftPanel.bodyFontFamily; wrapMode: Text.WordWrap; width: parent.width }
                            }
                        }
                    }
                }

                Item {
                    visible: leftPanel.activeSection === "outline"
                    Layout.fillWidth: true
                    implicitHeight: 130

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 8
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 56
                            radius: 10
                            color: panelAltColor
                            border.width: 1
                            border.color: leftPanel.borderColor
                            Column {
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 4
                                Text { text: "Current Page"; color: leftPanel.inkColor; font.pixelSize: 13; font.bold: true; font.family: leftPanel.headingFontFamily }
                                Text { text: currentPageTitle + "  |  " + currentPageTemplateLabel + "  |  " + layerModel.count + " objects"; color: leftPanel.mutedInkColor; font.pixelSize: 11; font.family: leftPanel.bodyFontFamily }
                            }
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 56
                            radius: 10
                            color: panelAltColor
                            border.width: 1
                            border.color: leftPanel.borderColor
                            Column {
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 4
                                Text { text: "Selection"; color: leftPanel.inkColor; font.pixelSize: 13; font.bold: true; font.family: leftPanel.headingFontFamily }
                                Text { text: selectedItem ? selectedItem.nodeLabel : "No object selected"; color: leftPanel.mutedInkColor; font.pixelSize: 11; font.family: leftPanel.bodyFontFamily }
                            }
                        }
                    }
                }

                Item {
                    visible: leftPanel.activeSection === "preview"
                    Layout.fillWidth: true
                    implicitHeight: 96

                    Rectangle {
                        anchors.fill: parent
                        radius: 10
                        color: panelAltColor
                        border.width: 1
                        border.color: leftPanel.borderColor

                        Column {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 6
                            Text { text: "Runtime Alignment"; color: leftPanel.inkColor; font.pixelSize: 13; font.bold: true; font.family: leftPanel.headingFontFamily }
                            Text { text: "Current page maps to " + currentPageTemplateLabel + ". Runtime currently supports overview, overview P0, process P0, process, detail, video, and video P0 template families."; color: leftPanel.mutedInkColor; wrapMode: Text.WordWrap; width: parent.width; font.pixelSize: 11; font.family: leftPanel.bodyFontFamily }
                        }
                    }
                }
            }
        }
    }

    function sidebarSectionTitle() {
        switch (leftPanel.activeSection) {
        case "project":
            return "Project"
        case "layers":
            return "Layers"
        case "resources":
            return "Resources"
        case "outline":
            return "Outline"
        case "preview":
            return "Preview"
        case "components":
            return "组件库"
        case "deviceModel":
            return "设备模型"
        case "fbEditor":
            return "FB 编辑器"
        default:
            return "Library"
        }
    }

    function sidebarSectionDescription() {
        switch (leftPanel.activeSection) {
        case "project":
            return "Project actions, template-based pages, and workspace state."
        case "layers":
            return "Inspect the current page stacking order and selection."
        case "resources":
            return "Browse runtime SVG assets and frozen resource metadata."
        case "outline":
            return "Navigate page-level structure without leaving the canvas."
        case "preview":
            return "Keep runtime-facing template context visible without leaving the editor."
        case "components":
            return "浏览并拖拽控件到画布中。支持按分类筛选和名称搜索。"
        case "deviceModel":
            return "设备模型层级结构"
        case "fbEditor":
            return "功能块编辑画布"
        default:
            return "Insert industrial layout blocks, monitoring components, process glyphs, and icons."
        }
    }

    // 侧栏 section 图标：deviceModel / fbEditor 复用侧栏导航已有的 SVG 资源，保持风格一致
    function sidebarSectionIcon() {
        switch (leftPanel.activeSection) {
        case "deviceModel":
            return "qrc:/assets/primitives/icons/project-tree/project-tree-device-model.svg"
        case "fbEditor":
            return "qrc:/assets/primitives/icons/binding/binding-action.svg"
        default:
            return ""
        }
    }

    // External properties and signals
    property var templateModel
    property var pageModel
    property var layerModel
    property var libraryModel
    property var assetModel
    property var assetComponents: []
    property string selectedTemplateKey: ""
    property string selectedTemplateLabel: ""
    property string selectedTemplateDescription: ""
    property string selectedTemplateShortLabel: ""
    property int currentPageIndex: -1
    property string currentPageTitle: ""
    property string currentPageTemplateKey: ""
    property string currentPageTemplateLabel: ""
    property string selectedLibraryKind: ""
    property string selectedLibraryLabel: ""
    property string selectedLibraryCategory: ""
    property string selectedLibraryDetail: ""
    property string selectedLibrarySourceType: ""
    property string selectedLibraryAssetFile: ""
    property color selectedLibraryFill: "transparent"
    property int selectedAssetIndex: -1
    property var selectedItem
    property var projectTags: []
    property var canvasItemsLayer
    property var p0PresetConfigs
    property var p0OverviewPresetConfigs
    property var p0VideoPresetConfigs
    property color panelAltColor: "#0d1621"
    property color panelSoftColor: "#152534"
    property color highlightColor: "#2f9cff"
    // Project panel metadata properties
    property string projectPanelName: ""
    property string projectPanelAuthor: ""
    property string projectPanelVersion: ""
    property string projectPanelDescription: ""
    property string projectPanelCreated: ""
    property string projectPanelModified: ""
    property int projectPanelThemeIndex: 0

    signal newProjectRequested()
    signal openProjectRequested()
    signal saveProjectRequested()
    signal selectedTemplateKeyChangedByUser(string templateKey)
    signal createTemplatePageRequested()
    signal buildOverviewStarterRequested()
    signal buildVideoStarterRequested()
    signal buildOverviewAssemblyRequested()
    signal buildVideoAssemblyRequested()
    signal buildProcessStarterRequested()
    signal buildProcessAssemblyRequested()
    signal selectLibraryEntry(string kind, string label, color fill, string category, string detail, string sourceType, string assetFile)
    signal insertSelectedLibraryItem()
    signal updatePresetConfig(string presetKind, string key, string value)
    signal buildVideoP0AssemblyOnCurrentPage()
    signal rebuildOverviewP0AssemblyFromPresetDefaults()
    signal rebuildP0AssemblyFromPresetDefaults()
    signal switchPage(int index)
    signal selectCanvasItem(var item, string message)
    signal assetUrl(string file)
}
