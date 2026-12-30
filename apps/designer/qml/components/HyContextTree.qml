pragma ComponentBehavior: Bound

// #1177 B｜上下文资源树（HY-UX-DES-002「一级活动栏 → 上下文资源树 → 编辑器页签」第二层）。
// 全部节点来自壳对当前工程唯一权威 ProjectDocument 的只读投影（画面/点位/数据源），
// 不缓存第二份工程事实；未打开工程时显式空态，绝不用固定演示工程冒充真实资源。
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

// 资源树右键菜单项：{ text, action, enabled }；action 由调用方在 onContextAction 中处理。
// 统一定义在此，避免每个 delegate 内联 Menu 造成菜单行为漂移。

Rectangle {
    id: root
    color: HyTokens.surfacePanel

    property var workbench: ({})
    property string projectName: ""
    property bool projectReady: false
    property bool projectDirty: false
    property bool validationRan: false
    property bool validationStale: false
    property var validationErrors: []
    property var validationWarnings: []
    property var projectPages: []
    property var projectTags: []
    property var dataSources: []
    property var modelObjects: []
    property var workspacePages: []
    // 左栏三视图：只切换呈现，不建立第二份工程/资产事实源。
    property string viewMode: "resources"
    property var activeEditorSession: ({})
    property var typedSelection: ({})
    property var insertableAssets: []
    property var canvasOutline: ({ projectId: "", screenId: "", title: "", items: [] })
    property string assetSearchQuery: ""
    signal canvasOutlineActivated(string projectId, string screenId, string widgetId)
    signal assetActivated(string assetId)
    property string workspaceLabel: ""
    property string workspaceId: ""
    property string activePageId: ""
    // 资源树按当前工作区聚焦：只显示与该工作区职责相关的工程资源组，避免跨工作区上下文混乱。
    readonly property bool modelFocus: workspaceId === "model"
    // 项目工作区是工程状态与任务入口，不是工程文件树；画面/点位只留在各自工作区。
    readonly property bool projectFocus: workspaceId === "project"
    readonly property bool showScreens: workspaceId === "screen"
    readonly property bool showTags: workspaceId === "data" || workspaceId === "logic"
    readonly property bool showSources: workspaceId === "data"
    property string selectedScreenId: ""
    // 模型对象选中态来自 Shell 的全局 selectedObjectId，与画布/检查器共享同一事实。
    property string selectedObjectId: ""

    readonly property var lifecycle: (root.workbench && root.workbench.lifecycle)
        ? root.workbench.lifecycle : ({ stage: "未打开工程", summary: "", primaryLabel: "", primaryAction: "welcome", tone: "muted", step: 0 })
    readonly property bool entryContext: (root.workbench && root.workbench.shell && root.workbench.shell.contextPanel)
        ? root.workbench.shell.contextPanel.mode === "entry" : false
    onEntryContextChanged: {
        if (root.entryContext) {
            root.viewMode = "resources"
            root.assetSearchQuery = ""
        }
    }
    signal lifecycleActionRequested(string action)
    signal entryModeRequested(string mode)

    property bool screensExpanded: true
    property bool tagsExpanded: true
    property bool sourcesExpanded: true
    property bool toolsExpanded: false
    // 模型四类分组的展开态是纯 UI 状态，不改变工程事实；默认全展开保持现有可发现性。
    property var modelCategoriesExpanded: []
    property string searchQuery: ""
    readonly property bool searching: searchQuery.trim().length > 0
    // Shell Ctrl+K 聚焦桥接：只传递用户意图，不复制任何工程事实。
    property int focusSearchTick: 0
    property string viewBeforeSearch: "resources"
    onFocusSearchTickChanged: {
        if (focusSearchTick <= 0) return
        if (root.viewMode !== "resources") root.viewBeforeSearch = root.viewMode
        root.viewMode = "resources"
        resourceSearch.forceActiveFocus()
    }

    // Search the existing read-only project projections; never cache or
    // fabricate a second project/resource model for navigation.
    function matches(text) {
        return searchQuery.trim().length === 0
                || String(text || "").toLocaleLowerCase().indexOf(
                    searchQuery.trim().toLocaleLowerCase()) !== -1
    }
    function filtered(items, labelKey, fallbackKey) {
        const result = []
        const data = items || []
        for (let i = 0; i < data.length; ++i) {
            const item = data[i]
            if (matches(item[labelKey]) || (fallbackKey && matches(item[fallbackKey])))
                result.push(item)
        }
        return result
    }

    signal pageActivated(string pageId)
    signal screenResourceActivated(string pageId, string intent)
    signal dataSourceActivated(string sourceId)
    signal tagResourceActivated(string tagName)
    signal overviewActivated()
    signal screenCreateRequested()
    signal screenDeleteRequested(string pageId)
    signal modelObjectActivated(string category, string objectId)
    signal modelCategoryRequested(string category, string action)
    signal presentationModeActivated(string mode)

    component TreeRow: Rectangle {
        id: treeRow
        required property string label
        property string meta: ""
        property url previewSource: ""
        property int indent: 0
        property bool selected: false
        property bool expandable: false
        property bool expanded: false
        property var contextItems: []
        signal rowClicked()
        signal contextAction(string action)

        width: parent ? parent.width : 0
        implicitHeight: 28
        radius: HyTokens.radiusSm
        color: treeRow.selected ? HyTokens.selectionBackground
               : rowHover.hovered ? HyTokens.surfacePanelAlt : "transparent"

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 8 + treeRow.indent
            anchors.rightMargin: 8
            spacing: 6

            Text {
                visible: treeRow.expandable
                text: treeRow.expanded ? "▾" : "▸"
                color: HyTokens.selectedForeground(treeRow.selected, HyTokens.textSecondary)
                font.pixelSize: 10
                font.family: HyTokens.fontFamily
                Layout.preferredWidth: 10
            }
            Item {
                visible: !treeRow.expandable && String(treeRow.previewSource).length === 0
                Layout.preferredWidth: 10
                Layout.preferredHeight: 1
            }
            Image {
                visible: String(treeRow.previewSource).length > 0
                source: treeRow.previewSource
                fillMode: Image.PreserveAspectFit
                Layout.preferredWidth: 44
                Layout.preferredHeight: 32
                asynchronous: true
            }

            Text {
                text: treeRow.label
                color: treeRow.selected ? HyTokens.selectionText : HyTokens.textPrimary
                font.pixelSize: HyTokens.fontSizeControl
                font.family: HyTokens.fontFamily
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
            Text {
                visible: treeRow.meta.length > 0
                text: treeRow.meta
                color: HyTokens.selectedForeground(treeRow.selected, HyTokens.textDisabled)
                font.pixelSize: HyTokens.fontSizeCaption
                font.family: HyTokens.fontFamily
            }
        }

        HoverHandler { id: rowHover }
        TapHandler { onTapped: treeRow.rowClicked() }
        TapHandler {
            acceptedButtons: Qt.RightButton
            onTapped: {
                if (treeRow.contextItems.length > 0) treeMenu.popup()
            }
        }
        Menu {
            id: treeMenu
            Repeater {
                model: treeRow.contextItems
                delegate: MenuItem {
                    required property var modelData
                    text: modelData.text || ""
                    enabled: modelData.enabled !== false
                    onTriggered: treeRow.contextAction(modelData.action || "")
                }
            }
        }
    }

    component SectionLabel: Text {
        required property string label
        text: label
        color: HyTokens.textSecondary
        font.pixelSize: HyTokens.fontSizeCaption
        font.weight: HyTokens.fontWeightTitle
        font.family: HyTokens.fontFamily
        Layout.fillWidth: true
        Layout.topMargin: 6
        Layout.bottomMargin: 2
    }

    RowLayout {
        id: viewSwitcher
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: root.entryContext ? 0 : 34
        visible: !root.entryContext
        spacing: 2
        anchors.leftMargin: 4
        anchors.rightMargin: 4

        Repeater {
            model: [
                { key: "resources", label: "资源" },
                { key: "outline", label: "大纲" },
                { key: "assets", label: "资产" }
            ]
            delegate: HyToolButton {
                required property var modelData
                Layout.fillWidth: true
                Layout.preferredHeight: 26
                checkable: true
                checked: root.viewMode === modelData.key
                text: modelData.label
                objectName: "contextView-" + modelData.key
                onClicked: root.viewMode = modelData.key
            }
        }
    }

    Flickable {
        visible: root.viewMode === "resources"
        anchors.top: viewSwitcher.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        contentHeight: treeColumn.implicitHeight + 16
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: treeColumn
            width: parent.width - 8
            x: 4
            y: 8
            spacing: 1

            // Professional project navigator: one predictable search field
            // for resources and current-workspace commands.
            TextField {
                id: resourceSearch
                objectName: "resourceSearch"
                visible: !root.entryContext
                Layout.fillWidth: true
                Layout.preferredHeight: 34
                placeholderText: "搜索工程资源与工具"
                text: root.searchQuery
                onTextEdited: root.searchQuery = text
                selectByMouse: true
                font.family: HyTokens.fontFamily
                font.pixelSize: HyTokens.fontSizeControl
                color: HyTokens.textPrimary
                background: Rectangle {
                    radius: HyTokens.radiusSm
                    color: HyTokens.surfacePanelAlt
                    border.width: resourceSearch.activeFocus ? 2 : 1
                    border.color: resourceSearch.activeFocus
                                  ? HyTokens.brandPrimary : HyTokens.borderSubtle
                }
                Keys.onEscapePressed: {
                    root.searchQuery = ""
                    root.viewMode = root.viewBeforeSearch
                    resourceSearch.focus = false
                }
            }

            // 入口态：上下文面板是工程资源导航，不是第二个工程入口。
            // 未打开工程时给出显式空态与将出现的资源类别，不伪造资源、不重复主区三模式。
            Rectangle {
                Layout.fillWidth: true
                visible: root.entryContext && root.searchQuery.length === 0
                implicitHeight: 76
                radius: HyTokens.radiusXs
                color: HyTokens.surfacePanelAlt
                border.width: 1
                border.color: HyTokens.borderSubtle
                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    anchors.topMargin: 8
                    anchors.bottomMargin: 8
                    spacing: 2
                    Text {
                        text: "工程资源"
                        color: HyTokens.textPrimary
                        font.pixelSize: HyTokens.fontSizeBody
                        font.weight: HyTokens.fontWeightTitle
                        font.family: HyTokens.fontFamily
                        Layout.fillWidth: true
                    }
                    Text {
                        text: "打开或创建工程后，在这里浏览模型、画面、点位与数据源"
                        color: HyTokens.textSecondary
                        font.pixelSize: HyTokens.fontSizeCaption
                        font.family: HyTokens.fontFamily
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                }
            }
            SectionLabel {
                label: "未打开工程"
                visible: root.entryContext && root.searchQuery.length === 0
            }
            Text {
                visible: root.entryContext && root.searchQuery.length === 0
                text: "　模型 · 画面 · 点位 · 数据源 · 逻辑"
                color: HyTokens.textDisabled
                font.pixelSize: HyTokens.fontSizeCaption
                font.family: HyTokens.fontFamily
                Layout.fillWidth: true
            }

            // 工程上下文：随 currentProject 变化，只在工程态显示；入口态由上方资源空态承接。
            Rectangle {
                Layout.fillWidth: true
                visible: !root.entryContext && root.searchQuery.length === 0
                implicitHeight: 46
                radius: HyTokens.radiusMd
                color: HyTokens.surfacePanelAlt
                border.width: 1
                border.color: HyTokens.borderSubtle

                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    anchors.topMargin: 7
                    spacing: 2

                    Text {
                        text: root.workspaceLabel.length > 0 ? root.workspaceLabel : "工程上下文"
                        color: HyTokens.textPrimary
                        font.pixelSize: HyTokens.fontSizeBody
                        font.weight: HyTokens.fontWeightTitle
                        font.family: HyTokens.fontFamily
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Text {
                        text: root.projectDirty
                              ? "有未保存修改 · 工作区命令需先保存"
                              : (root.workspaceLabel.length > 0
                                 ? "工程资源 · 工作区可用"
                                 : "工程就绪 · 工作区可用")
                        color: HyTokens.textSecondary
                        font.pixelSize: HyTokens.fontSizeCaption
                        font.family: HyTokens.fontFamily
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }

                TapHandler { onTapped: root.overviewActivated() }
            }

            // 项目驾驶舱打开时，生命周期由主区独占表达；资源树只保留导航职责。
            // 离开驾驶舱后，树才提供精简状态入口，避免同屏重复同一事实。
            SectionLabel {
                label: "工程生命周期"
                visible: !root.entryContext && root.projectFocus && root.activePageId !== "projectOverview" && root.searchQuery.length === 0
            }
            TreeRow {
                label: root.lifecycle.stage
                meta: (root.lifecycle.step + 1) + "/4"
                visible: !root.entryContext && root.projectFocus && root.activePageId !== "projectOverview" && root.searchQuery.length === 0
                onRowClicked: root.overviewActivated()
            }
            TreeRow {
                label: root.lifecycle.primaryLabel
                meta: "当前主操作"
                visible: !root.entryContext && root.projectFocus && root.activePageId !== "projectOverview" && root.searchQuery.length === 0
                onRowClicked: root.lifecycleActionRequested(String(root.lifecycle.primaryAction))
            }

            // 工作区切换由活动栏唯一承担；资源树只呈现工程资源与当前对象，
            // 不再重复一份页面快捷目录（Designer 整机整改：去重复页面入口）。

            // 模型工作区：唯一资源树直接呈现四类工业业务对象，按稳定 category/id 定位实际编辑器。
            // 分类行本体可点（进入对应编辑器管理），行内 ＋ 提供一步可达的新建动作（F-11 可发现性）。
            SectionLabel { label: "工业业务对象"; visible: !root.entryContext && root.modelFocus && root.searchQuery.length === 0 }
            Repeater {
                model: root.modelFocus ? [
                    { category: "industrialObjectType", label: "对象类型" },
                    { category: "industrialObject", label: "对象实例" },
                    { category: "industrialAppDefinition", label: "应用定义" },
                    { category: "industrialApp", label: "应用实例" }
                ] : []
                delegate: Column {
                    id: categoryGroup
                    required property var modelData
                    readonly property string categoryId: String(modelData.category || "")
                    readonly property bool expanded: root.searchQuery.trim().length > 0
                                                      || root.modelCategoriesExpanded.indexOf(categoryGroup.categoryId) >= 0
                    readonly property int count: root.modelObjects.filter(function (o) {
                        return o.category === categoryGroup.categoryId }).length
                    width: parent ? parent.width : 0
                    Component.onCompleted: {
                        if (root.modelCategoriesExpanded.indexOf(categoryGroup.categoryId) < 0)
                            root.modelCategoriesExpanded = root.modelCategoriesExpanded.concat([categoryGroup.categoryId])
                    }

                    Rectangle {
                        id: categoryHeader
                        width: parent ? parent.width : 0
                        implicitHeight: 28
                        radius: HyTokens.radiusSm
                        color: categoryHeaderHover.hovered ? HyTokens.surfacePanelAlt : "transparent"

                        MouseArea {
                            anchors.fill: parent
                            z: 0
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.modelCategoryRequested(categoryGroup.modelData.category, "manage")
                        }
                        HoverHandler { id: categoryHeaderHover }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 4
                            spacing: 6
                            z: 1

                            Item {
                                Layout.preferredWidth: 10
                                Layout.preferredHeight: 16
                                Text {
                                    anchors.centerIn: parent
                                    text: categoryGroup.expanded ? "▾" : "▸"
                                    color: HyTokens.textSecondary
                                    font.pixelSize: 10
                                    font.family: HyTokens.fontFamily
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    z: 2
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        if (root.searchQuery.trim().length > 0) return
                                        const list = root.modelCategoriesExpanded
                                        const idx = list.indexOf(categoryGroup.categoryId)
                                        root.modelCategoriesExpanded = idx >= 0
                                            ? list.filter(function (c) { return c !== categoryGroup.categoryId })
                                            : list.concat([categoryGroup.categoryId])
                                    }
                                }
                            }
                            Text {
                                text: categoryGroup.modelData.label
                                color: HyTokens.textPrimary
                                font.pixelSize: HyTokens.fontSizeControl
                                font.family: HyTokens.fontFamily
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            Text {
                                text: String(categoryGroup.count)
                                color: HyTokens.textDisabled
                                font.pixelSize: HyTokens.fontSizeCaption
                                font.family: HyTokens.fontFamily
                            }
                            HyToolButton {
                                text: "＋"
                                implicitWidth: 22
                                implicitHeight: 22
                                ToolTip.text: "新建" + categoryGroup.modelData.label
                                onClicked: root.modelCategoryRequested(categoryGroup.modelData.category, "create")
                            }
                        }
                    }
                    Text {
                        visible: categoryGroup.expanded && categoryGroup.count === 0 && root.searchQuery.trim().length === 0
                        text: "　暂无" + categoryGroup.modelData.label + "——点击 ＋ 新建"
                        color: HyTokens.textDisabled
                        font.pixelSize: HyTokens.fontSizeCaption
                        font.family: HyTokens.fontFamily
                        Layout.fillWidth: true
                    }
                    Repeater {
                        model: categoryGroup.expanded
                               ? root.filtered(root.modelObjects.filter(function (o) {
                                     return o.category === categoryGroup.categoryId }), "label", "id")
                               : []
                        delegate: TreeRow {
                            required property var modelData
                            label: modelData.label || modelData.id
                            indent: 14
                            // 与画布/检查器共享同一选中事实，不在此写本地副本。
                            selected: root.selectedObjectId === String(modelData.id || "")
                            contextItems: [{ text: "在模型工作区定位", action: "locate" }]
                            onContextAction: root.modelObjectActivated(categoryGroup.categoryId, modelData.id)
                            onRowClicked: root.modelObjectActivated(categoryGroup.categoryId, modelData.id)
                        }
                    }
                }
            }

            // 画面工作区：表现资产的浏览/定义/图元实例在同一个 library 页按业务模式承载。
            SectionLabel { label: "表现资产"; visible: !root.entryContext && workspaceId === "screen" && root.searchQuery.length === 0 }
            TreeRow {
                label: "浏览资产"
                indent: 14
                visible: !root.entryContext && workspaceId === "screen" && root.searchQuery.length === 0
                onRowClicked: root.presentationModeActivated("browse")
            }
            TreeRow {
                label: "表现类型定义"
                indent: 14
                visible: !root.entryContext && workspaceId === "screen" && root.searchQuery.length === 0
                onRowClicked: root.presentationModeActivated("presentationDefinition")
            }
            TreeRow {
                label: "图元实例与升级"
                indent: 14
                visible: !root.entryContext && workspaceId === "screen" && root.searchQuery.length === 0
                onRowClicked: root.presentationModeActivated("presentationInstances")
            }

            SectionLabel { label: "工程资源"; visible: !root.entryContext && root.searchQuery.length === 0 && (root.showScreens || root.showTags || root.showSources) }

            // 搜索始终跨四类真实投影分组；不依赖当前工作区可见性，不缓存第二份工程事实。
            SectionLabel { label: "搜索结果 · 模型"; visible: !root.entryContext && root.searching && root.filtered(root.modelObjects, "label", "id").length > 0 }
            Repeater {
                model: !root.entryContext && root.searching ? root.filtered(root.modelObjects, "label", "id") : []
                delegate: TreeRow {
                    required property var modelData
                    label: modelData.label || modelData.id || "模型资源"
                    meta: modelData.category || "模型"
                    indent: 30
                    onRowClicked: root.modelObjectActivated(modelData.category || modelData.categoryId || "model", modelData.id || "")
                }
            }
            SectionLabel { label: "搜索结果 · 画面"; visible: !root.entryContext && root.searching && root.filtered(root.projectPages, "label", "id").length > 0 }
            Repeater {
                model: !root.entryContext && root.searching ? root.filtered(root.projectPages, "label", "id") : []
                delegate: TreeRow {
                    required property var modelData
                    label: modelData.label || modelData.id || "画面"
                    meta: "画面"
                    indent: 30
                    onRowClicked: root.screenResourceActivated(modelData.id || "", "open")
                }
            }
            SectionLabel { label: "搜索结果 · 点位"; visible: !root.entryContext && root.searching && root.filtered(root.projectTags, "name", "id").length > 0 }
            Repeater {
                model: !root.entryContext && root.searching ? root.filtered(root.projectTags, "name", "id") : []
                delegate: TreeRow {
                    required property var modelData
                    label: modelData.name || modelData.id || "点位"
                    meta: modelData.unit || "点位"
                    indent: 30
                    onRowClicked: root.tagResourceActivated(modelData.name || "")
                }
            }
            SectionLabel { label: "搜索结果 · 数据源"; visible: !root.entryContext && root.searching && root.filtered(root.dataSources, "name", "id").length > 0 }
            Repeater {
                model: !root.entryContext && root.searching ? root.filtered(root.dataSources, "name", "id") : []
                delegate: TreeRow {
                    required property var modelData
                    label: modelData.name || modelData.id || "数据源"
                    meta: "数据源"
                    indent: 30
                    onRowClicked: root.dataSourceActivated(String(modelData.id || ""))
                }
            }
            Text {
                objectName: "resourceSearchEmptyState"
                visible: !root.entryContext && root.searching
                    && root.filtered(root.modelObjects, "label", "id").length === 0
                    && root.filtered(root.projectPages, "label", "id").length === 0
                    && root.filtered(root.projectTags, "name", "id").length === 0
                    && root.filtered(root.dataSources, "name", "id").length === 0
                text: "　未找到匹配的工程资源"
                color: HyTokens.textDisabled
                font.pixelSize: HyTokens.fontSizeCaption
                font.family: HyTokens.fontFamily
                Layout.fillWidth: true
            }

            TreeRow {
                label: root.projectReady ? "当前工程" : "（无工程）"
                visible: !root.entryContext && root.searchQuery.trim().length === 0 && !root.projectFocus
                expandable: true
                expanded: true
                onRowClicked: root.overviewActivated()
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 28
                radius: HyTokens.radiusSm
                color: screenHeaderHover.hovered ? HyTokens.surfacePanelAlt : "transparent"
                visible: !root.entryContext && root.searchQuery.trim().length === 0 && root.showScreens

                MouseArea {
                    id: screenHeaderArea
                    anchors.fill: parent
                    z: 0
                    onClicked: root.screensExpanded = !root.screensExpanded
                }
                HoverHandler { id: screenHeaderHover }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 22
                    anchors.rightMargin: 6
                    spacing: 4
                    z: 1

                    Text {
                        text: root.screensExpanded ? "▾" : "▸"
                        color: HyTokens.textSecondary
                        font.pixelSize: 10
                        font.family: HyTokens.fontFamily
                    }
                    Text {
                        text: "画面"
                        color: HyTokens.textPrimary
                        font.pixelSize: HyTokens.fontSizeControl
                        font.family: HyTokens.fontFamily
                        Layout.fillWidth: true
                    }
                    Text {
                        text: root.projectPages.length + " 页"
                        color: HyTokens.textDisabled
                        font.pixelSize: HyTokens.fontSizeCaption
                        font.family: HyTokens.fontFamily
                    }
                    HyToolButton {
                        text: "+"
                        implicitWidth: 22
                        implicitHeight: 22
                        ToolTip.text: "新增画面"
                        onClicked: root.screenCreateRequested()
                    }
                    HyToolButton {
                        text: "−"
                        implicitWidth: 22
                        implicitHeight: 22
                        enabled: root.selectedScreenId.length > 0 && root.projectPages.length > 1
                        ToolTip.text: "删除当前画面"
                        onClicked: root.screenDeleteRequested(root.selectedScreenId)
                    }
                }
            }
            Repeater {
                model: root.showScreens && (root.screensExpanded || root.searchQuery.trim().length > 0)
                       ? root.filtered(root.projectPages, "label", "id") : []
                delegate: TreeRow {
                    required property var modelData
                    label: modelData.label || modelData.id || "画面"
                    meta: ""
                    indent: 30
                    selected: root.selectedScreenId === (modelData.id || "")
                    contextItems: [
                        { text: "在画布中打开", action: "open" },
                        { text: "页面管理", action: "manage" },
                        { text: "删除画面", action: "delete", enabled: root.projectPages.length > 1 }
                    ]
                    onContextAction: function (action) {
                        if (action === "open") root.screenResourceActivated(modelData.id || "", "open")
                        else if (action === "manage") root.screenResourceActivated(modelData.id || "", "manage")
                        else if (action === "delete") root.screenDeleteRequested(modelData.id || "")
                    }
                    // selectedScreenId 由 Shell 绑定为真实当前画布页签，不在此写本地副本，
                    // 避免资源树选中态与画布实际画面分叉后删除按钮指向错误对象。
                    onRowClicked: root.screenResourceActivated(modelData.id || "", "open")
                }
            }
            Text {
                visible: root.showScreens && root.searchQuery.trim().length === 0 && root.screensExpanded && root.projectPages.length === 0
                text: "　暂无画面页"
                color: HyTokens.textDisabled
                font.pixelSize: HyTokens.fontSizeCaption
                font.family: HyTokens.fontFamily
                Layout.fillWidth: true
            }

            TreeRow {
                label: "点位 / Tag"
                visible: !root.entryContext && root.searchQuery.trim().length === 0 && root.showTags
                meta: root.projectTags.length + " 点"
                indent: 14
                expandable: true
                expanded: root.tagsExpanded
                onRowClicked: root.tagsExpanded = !root.tagsExpanded
            }
            Repeater {
                model: root.showTags && (root.tagsExpanded || root.searchQuery.trim().length > 0)
                       ? root.filtered(root.projectTags, "name", "unit") : []
                delegate: TreeRow {
                    required property var modelData
                    label: modelData.name || "点位"
                    meta: modelData.unit ? modelData.unit : ""
                    indent: 30
                    contextItems: [{ text: "在数据工作区定位", action: "locate" }]
                    onContextAction: root.tagResourceActivated(modelData.name || "")
                    onRowClicked: root.tagResourceActivated(modelData.name || "")
                }
            }
            Text {
                visible: root.showTags && root.searchQuery.trim().length === 0 && root.tagsExpanded && root.projectTags.length === 0
                text: "　暂无点位定义"
                color: HyTokens.textDisabled
                font.pixelSize: HyTokens.fontSizeCaption
                font.family: HyTokens.fontFamily
                Layout.fillWidth: true
            }

            TreeRow {
                label: "数据源"
                visible: !root.entryContext && root.searchQuery.trim().length === 0 && root.showSources
                meta: root.dataSources.length + " 源"
                indent: 14
                expandable: true
                expanded: root.sourcesExpanded
                onRowClicked: root.sourcesExpanded = !root.sourcesExpanded
            }
            Repeater {
                model: root.showSources && (root.sourcesExpanded || root.searchQuery.trim().length > 0)
                       ? root.filtered(root.dataSources, "name", "id") : []
                delegate: TreeRow {
                    required property var modelData
                    label: modelData.name || modelData.id || "数据源"
                    meta: "源"
                    indent: 30
                    contextItems: [{ text: "在数据工作区定位", action: "locate" }]
                    onContextAction: root.dataSourceActivated(String(modelData.id || ""))
                    onRowClicked: root.dataSourceActivated(String(modelData.id || ""))
                }
            }
            Text {
                visible: root.showSources && root.searchQuery.trim().length === 0 && root.sourcesExpanded && root.dataSources.length === 0
                text: "　暂无数据源"
                color: HyTokens.textDisabled
                font.pixelSize: HyTokens.fontSizeCaption
                font.family: HyTokens.fontFamily
                Layout.fillWidth: true
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                Layout.topMargin: 8
                visible: root.searchQuery.trim().length === 0
                color: HyTokens.borderSubtle
            }

        }
    }

    // 当前编辑对象大纲：只消费 Shell 的活动会话与 Controller 只读投影。
    Flickable {
        id: outlineView
        visible: root.viewMode === "outline" && !root.entryContext
        anchors.top: viewSwitcher.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        contentHeight: outlineColumn.implicitHeight + 16
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: outlineColumn
            width: parent.width - 8
            x: 4
            y: 8
            spacing: 1

            SectionLabel { label: "当前编辑会话" }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 62
                radius: HyTokens.radiusXs
                color: HyTokens.surfacePanelAlt
                border.width: 1
                border.color: HyTokens.borderSubtle
                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    anchors.topMargin: 8
                    anchors.bottomMargin: 8
                    spacing: 2
                    Text {
                        text: root.activeEditorSession.title || "未选择编辑对象"
                        color: HyTokens.textPrimary
                        font.pixelSize: HyTokens.fontSizeControl
                        font.family: HyTokens.fontFamily
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Text {
                        text: (root.activeEditorSession.kind || "") + " · "
                              + (root.activeEditorSession.pageId || "")
                        color: HyTokens.textSecondary
                        font.pixelSize: HyTokens.fontSizeCaption
                        font.family: HyTokens.fontFamily
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }
            }

            SectionLabel {
                label: root.canvasOutline.title || "当前画面"
                visible: root.canvasOutline.screenId.length > 0
            }
            Repeater {
                model: root.canvasOutline.screenId.length > 0 ? root.canvasOutline.items : []
                delegate: TreeRow {
                    required property var modelData
                    objectName: "canvasOutlineRow-" + modelData.id
                    label: modelData.label
                    selected: modelData.selected
                    onRowClicked: root.canvasOutlineActivated(modelData.projectId, modelData.screenId, modelData.id)
                }
            }
            Text {
                visible: root.canvasOutline.screenId.length > 0 && root.canvasOutline.items.length === 0
                text: "　当前画面暂无图元"
                color: HyTokens.textDisabled
                font.pixelSize: HyTokens.fontSizeCaption
                font.family: HyTokens.fontFamily
                Layout.fillWidth: true
            }
            SectionLabel { label: "同类对象"; visible: root.canvasOutline.screenId.length === 0 }

            Repeater {
                model: {
                    if (root.canvasOutline.screenId.length > 0) return []
                    const kind = root.activeEditorSession.kind || ""
                    if (!kind) return []
                    const rows = []
                    const data = root.modelObjects || []
                    for (let i = 0; i < data.length; ++i) {
                        if (data[i].category === kind) rows.push(data[i])
                    }
                    return root.filtered(rows, "label", "id")
                }
                delegate: TreeRow {
                    required property var modelData
                    label: modelData.label || modelData.id
                    meta: modelData.id
                    selected: modelData.id === root.typedSelection.resourceId
                    onRowClicked: root.modelObjectActivated(modelData.category, modelData.id)
                }
            }
            Text {
                visible: root.canvasOutline.screenId.length === 0 && (root.modelObjects || []).length === 0
                text: "　工程暂无同类对象"
                color: HyTokens.textDisabled
                font.pixelSize: HyTokens.fontSizeCaption
                font.family: HyTokens.fontFamily
                Layout.fillWidth: true
            }
        }
    }

    // 可插入资产：Controller 资产目录的真实只读投影，点击复用现有库入口。
    Flickable {
        id: assetView
        visible: root.viewMode === "assets" && !root.entryContext
        anchors.top: viewSwitcher.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        contentHeight: assetColumn.implicitHeight + 16
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: assetColumn
            width: parent.width - 8
            x: 4
            y: 8
            spacing: 1

            SectionLabel { label: "可插入资产" }
            TextField {
                objectName: "assetPaletteSearch"
                Layout.fillWidth: true
                placeholderText: "搜索资产"
                text: root.assetSearchQuery
                onTextEdited: root.assetSearchQuery = text
                selectByMouse: true
                font.family: HyTokens.fontFamily
                font.pixelSize: HyTokens.fontSizeControl
            }

            Repeater {
                id: assetRows
                model: {
                    const query = root.assetSearchQuery.trim().toLocaleLowerCase()
                    return (root.insertableAssets || []).filter(function (a) {
                        return !query || String(a.label || "").toLocaleLowerCase().indexOf(query) >= 0
                               || String(a.secondaryLabel || "").toLocaleLowerCase().indexOf(query) >= 0
                               || String(a.id || "").toLocaleLowerCase().indexOf(query) >= 0
                    })
                }
                delegate: TreeRow {
                    required property var modelData
                    objectName: "assetTreeRow-" + String(modelData.id || "")
                    label: modelData.label || modelData.id
                    meta: modelData.secondaryLabel || ""
                    previewSource: modelData.previewUri || ""
                    implicitHeight: 42
                    onRowClicked: root.assetActivated(String(modelData.id || ""))
                }
            }
            Text {
                visible: assetRows.count === 0
                text: root.assetSearchQuery.trim().length > 0 ? "　未找到匹配资产" : "　当前工程无可插入资产"
                color: HyTokens.textDisabled
                font.pixelSize: HyTokens.fontSizeCaption
                font.family: HyTokens.fontFamily
                Layout.fillWidth: true
            }
        }
    }
}
