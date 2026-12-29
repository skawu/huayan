pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0
import "../app/DesignerRecentProjects.js" as Recent

// 首页是工程入口台：顶部三选一决定用户意图，下方统一内容区只显示该意图需要的信息。
// 用户不会在首页看到多个职责混杂的区域；也不需要从首页跳到另一个向导页。
Rectangle {
    id: root

    property var workbench: ({})
    property string currentProjectName: ""
    property bool projectReady: false
    property bool prototypeMode: false
    property var publishBoundary: ({})
    property var recentProjects: []
    property string recentQuery: ""
    property int recentFilter: 0
    readonly property var displayedRecentProjects: Recent.filteredRows(root.recentProjects,
        root.recentQuery, root.recentFilter, Qt.platform.os === "windows")
    property var templates: []
    property string draftName: "未命名工程"
    property string entryMode: "open"
    property int selectedTemplateIndex: 0
    readonly property int recentRowHeight: 64
    readonly property int recentNameWidth: Math.max(116, Math.min(210, Math.floor(width * 0.18)))
    readonly property int recentActionsWidth: 224
    readonly property int openPanelHeight: root.recentProjects.length > 0
        ? Math.max(228, Math.min(512, 174 + root.displayedRecentProjects.length * (root.recentRowHeight + HyTokens.spaceSm)))
        : 176
    readonly property int templatePanelHeight: Math.max(224, 142 + root.templates.length * 68)
    readonly property int blankPanelHeight: 192

    readonly property var templateLabels: {
        const labels = []
        const items = root.templates || []
        for (let i = 0; i < items.length; ++i)
            labels.push(String((items[i] || {}).label || ("工程模板 " + (i + 1))))
        return labels
    }
    readonly property var selectedTemplate: {
        const items = root.templates || []
        const idx = root.selectedTemplateIndex
        return (idx >= 0 && idx < items.length) ? items[idx] : ({})
    }
    readonly property string selectedTemplateKey: String(root.selectedTemplate.key || "")

    signal newProjectRequested()
    signal templateProjectRequested()
    signal openProjectRequested()
    signal openSampleRequested()
    signal openRecentRequested(string filePath)
    signal openRecentRecordRequested(string recordKey)
    signal recentFavoriteRequested(string recordKey, bool selected)
    signal removeRecentRequested(string recordKey)
    signal recentProbePriorityRequested(string query, int mode)
    onRecentQueryChanged: recentProbePriorityRequested(recentQuery, recentFilter)
    onRecentFilterChanged: recentProbePriorityRequested(recentQuery, recentFilter)
    signal runProjectRequested()
    signal createBlankProjectRequested(string name)
    signal createFromTemplateRequested(string key, string name)
    signal returnCurrentProjectRequested()
    signal closeCurrentProjectRequested()

    color: HyTokens.surfaceCanvas

    onTemplatesChanged: {
        if (root.selectedTemplateIndex < 0 || root.selectedTemplateIndex >= root.templateLabels.length)
            root.selectedTemplateIndex = 0
    }

    function fileName(raw) {
        const text = String(raw || "").replace(/\\/g, "/")
        const parts = text.split("/")
        return parts.length > 0 ? parts[parts.length - 1] : ""
    }

    function compactPath(raw) {
        const text = String(raw || "").replace(/\\/g, "/")
        const parts = text.split("/").filter(function (p) { return p.length > 0 })
        if (parts.length === 0) return "本地工程"
        if (parts.length === 1) return parts[0]
        return parts[parts.length - 2] + "/" + parts[parts.length - 1]
    }

    function accessText(raw) {
        const n = Number(raw || 0)
        if (n > 0) return "最近访问 " + Qt.formatDateTime(new Date(n), "yyyy-MM-dd hh:mm")
        return "尚未记录访问时间"
    }

    // 摘要只消费真实工程元数据：描述 > 行业/场景 > 生命周期状态。
    // 不从工程名猜测行业或规模，不伪造缩略图。
    // 同名工程（不同文件）用父目录消歧，避免最近列表出现多行完全相同的「模板工程」。
    // 路径仍是技术细节：默认只显示父目录名，完整路径保留在按需展开项。
    function canOpenRecent(item) {
        const row = item || {}
        return row.available === true || (!row.availabilityKnown && !!row.path)
    }
    function requestRecentOpen(item) {
        if (!root.canOpenRecent(item)) return
        if (item.recordKey) root.openRecentRecordRequested(String(item.recordKey))
        else root.openRecentRequested(String(item.path || ""))
    }
    function displayProjectName(item) {
        const data = item || {}
        const name = String(data.name || root.fileName(data.path) || "未命名工程")
        let duplicates = 0
        const items = root.recentProjects || []
        for (let i = 0; i < items.length; ++i)
            if (String((items[i] || {}).name || "") === name) ++duplicates
        if (duplicates < 2) return name
        const parent = root.compactPath(data.path).split("/")[0]
        return parent && parent !== name ? name + " · " + parent : name
    }

    function duplicateRecentName(item) {
        const name = String((item || {}).name || "")
        return (root.recentProjects || []).filter(function (row) { return String(row.name || "") === name }).length > 1
    }
    function projectSummary(item) {
        const data = item || {}
        if (data.availabilityPending === true) return "正在核实工程位置"
        if (data.available === false)
            return data.availabilityKnown === false ? "历史位置无法核实 · 请重新选择工程文件"
                                                    : "文件不可用 · 可能已移动或删除"
        const description = String(data.description || "").trim()
        if (description.length > 0) return description
        const industry = String(data.industry || "").trim()
        const scenario = String(data.scenario || "").trim()
        if (industry.length > 0 && scenario.length > 0) return industry + " · " + scenario
        if (industry.length > 0) return industry + " · 本地工程"
        if (scenario.length > 0) return scenario + " · 本地工程"
        const status = String(data.status || "").toLowerCase()
        if (status === "active") return "活动工程 · 本地可继续"
        if (status === "frozen") return "冻结工程 · 本地可继续"
        if (status === "draft") return "草稿工程 · 本地可继续"
        return "本地工程 · 可继续编辑"
    }

    function modeTitle(mode) {
        if (mode === "template") return "从模板创建新项目"
        if (mode === "blank") return "新建空白项目"
        return "打开项目"
    }

    function modeSummary(mode) {
        if (mode === "template") return "从模板建立独立工程"
        if (mode === "blank") return "从零建立空白工程"
        return "继续本地工程"
    }

    component ModeSegment: Button {
        id: segment
        required property string mode
        property string stableName: ""
        signal modeSelected(string mode)

        Layout.fillWidth: true
        Layout.preferredWidth: 156
        Layout.minimumWidth: 96
        Layout.preferredHeight: 40
        padding: 0
        hoverEnabled: true
        objectName: segment.stableName
        text: root.modeTitle(segment.mode)
        Accessible.role: Accessible.Button
        Accessible.name: root.modeTitle(segment.mode)
        Accessible.description: root.modeSummary(segment.mode)
        Accessible.focusable: true
        onClicked: segment.modeSelected(segment.mode)

        readonly property bool selectedMode: root.entryMode === segment.mode

        background: Rectangle {
            color: segment.selectedMode ? HyTokens.selectionBackground
                   : segment.hovered ? HyTokens.surfacePanelAlt : HyTokens.surfacePanel
            border.width: segment.selectedMode ? 1 : 0
            border.color: HyTokens.selectedForeground(segment.selectedMode, segment.selectedMode ? HyTokens.brandPrimary : HyTokens.borderSubtle)
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: segment.selectedMode ? 2 : 1
                color: HyTokens.selectedForeground(segment.selectedMode, segment.selectedMode ? HyTokens.brandPrimary : HyTokens.borderSubtle)
            }
            Rectangle {
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 1
                color: HyTokens.borderSubtle
                visible: segment.mode !== "blank"
            }
        }
        contentItem: Item {
            Text {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.leftMargin: HyTokens.spaceMd
                anchors.rightMargin: HyTokens.spaceMd
                text: root.modeTitle(segment.mode)
                color: segment.selectedMode ? HyTokens.selectionText : HyTokens.textPrimary
                font.pixelSize: HyTokens.fontSizeBody
                font.weight: segment.selectedMode ? HyTokens.fontWeightTitle : HyTokens.fontWeightNormal
                font.family: HyTokens.fontFamily
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
            }
        }
    }

    component SectionTitle: Text {
        required property string label
        text: label
        color: HyTokens.textPrimary
        font.pixelSize: HyTokens.fontSizePanelTitle
        font.weight: HyTokens.fontWeightTitle
        font.family: HyTokens.fontFamily
        Layout.fillWidth: true
    }

    component SmallButton: Button {
        id: smallButton
        required property string label
        property string stableName: ""
        property bool emphasized: false
        signal actionClicked()

        Layout.preferredHeight: HyTokens.controlHeightMd
        padding: 0
        leftPadding: HyTokens.controlPaddingX
        rightPadding: HyTokens.controlPaddingX
        hoverEnabled: true
        objectName: smallButton.stableName
        text: smallButton.label
        Accessible.role: Accessible.Button
        Accessible.name: smallButton.label
        Accessible.focusable: true
        onClicked: smallButton.actionClicked()
        background: Rectangle {
            radius: HyTokens.radiusSm
            color: smallButton.emphasized
                   ? (smallButton.hovered ? HyTokens.brandPrimaryHover : HyTokens.brandPrimary)
                   : (smallButton.hovered ? HyTokens.surfacePanelAlt : HyTokens.surfacePanel)
            border.width: smallButton.activeFocus ? HyTokens.focusRingWidth : HyTokens.borderWidthDefault
            border.color: smallButton.activeFocus ? HyTokens.borderFocus : smallButton.emphasized ? HyTokens.brandPrimary : HyTokens.borderSubtle
        }
        contentItem: Text {
            text: smallButton.label
            color: smallButton.emphasized ? HyTokens.textOnAccent : HyTokens.textPrimary
            font.pixelSize: HyTokens.fontSizeControl
            font.weight: HyTokens.fontWeightControl
            font.family: HyTokens.fontFamily
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    Flickable {
        id: welcomeFlick
        anchors.fill: parent
        contentWidth: welcomeFlick.width
        contentHeight: Math.max(welcomeFlick.height, mainColumn.implicitHeight + 48)
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: mainColumn
            // Human 决策：顶部对齐、4/8 栅格、工程 IDE 布局，不居中、不随内容移动。
            // 高度由窗口决定而非模式决定；三模式切换只替换内容，不移动或缩放容器。
            width: Math.max(360, Math.min(welcomeFlick.width - 64, 1320))
            x: Math.max(32, (welcomeFlick.width - width) / 2)
            y: HyTokens.spaceXl
            // 入口主区按内容自然高度顶部对齐，不用全高空白容器充数；
            // 有历史工程时表格增高，无历史时保持紧凑空态，剩余为画布表面。
            spacing: HyTokens.spaceMd

            // 启动工作台：主标题、任务说明与真实历史数量，避免三块控件悬浮在无层级空白中。
            RowLayout {
                Layout.fillWidth: true
                Layout.preferredHeight: 64
                spacing: HyTokens.spaceMd
                Rectangle {
                    Layout.preferredWidth: HyTokens.selectionBarWidth
                    Layout.preferredHeight: 42
                    color: HyTokens.brandPrimary
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: HyTokens.spaceXs
                    Text {
                        objectName: "homeWorkspaceTitle"
                        text: "工程工作台"
                        color: HyTokens.textPrimary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: HyTokens.fontSizeWorkspaceTitle
                        font.weight: HyTokens.fontWeightTitle
                    }
                    Text {
                        Layout.fillWidth: true
                        text: "打开本地工程，或创建一个独立的新工程。"
                        color: HyTokens.textSecondary
                        font.family: HyTokens.fontFamily
                        font.pixelSize: HyTokens.fontSizeBody
                        elide: Text.ElideRight
                    }
                }
                Text {
                    text: "本地历史 " + root.recentProjects.length + " 项"
                    color: HyTokens.textSecondary
                    font.family: HyTokens.fontFamily
                    font.pixelSize: HyTokens.fontSizeControl
                    Layout.alignment: Qt.AlignVCenter
                    visible: root.width >= 640
                }
            }

            // 返回/关闭只在工程会话存在时出现；入口态不占固定行高，避免表头被推到页面中部。
            RowLayout {
                Layout.fillWidth: true
                Layout.preferredHeight: root.workbench.commands && (root.workbench.commands.canReturnCurrentProject || root.workbench.commands.canCloseCurrentProject)
                                       ? 32 : 0
                visible: Layout.preferredHeight > 0
                Item { Layout.fillWidth: true }
                SmallButton {
                    visible: !!(root.workbench.commands && root.workbench.commands.canReturnCurrentProject)
                    label: "返回当前工程"
                    stableName: "homeReturnCurrentProject"
                    emphasized: true
                    onActionClicked: root.returnCurrentProjectRequested()
                }
                SmallButton {
                    visible: !!(root.workbench.commands && root.workbench.commands.canCloseCurrentProject)
                    label: "关闭当前工程"
                    stableName: "homeCloseCurrentProject"
                    onActionClicked: root.closeCurrentProjectRequested()
                }
            }

            Rectangle {
                objectName: "homeModeSwitch"
                // 三个入口是紧凑的模式切换，不横铺满主工作区宽度（桌面 IDE 不是 Web 分段大横条）。
                Layout.preferredWidth: Math.min(468, mainColumn.width)
                Layout.preferredHeight: 40
                Layout.minimumHeight: 40
                Layout.maximumHeight: 40
                Layout.alignment: Qt.AlignLeft
                radius: HyTokens.radiusXs
                color: HyTokens.surfacePanel
                border.width: 1
                border.color: HyTokens.borderSubtle
                clip: true
                RowLayout {
                    anchors.fill: parent
                    spacing: 0
                    ModeSegment {
                        mode: "open"
                        stableName: "p01Mode-open"
                        onModeSelected: function(mode) { root.entryMode = mode }
                    }
                    ModeSegment {
                        mode: "template"
                        stableName: "p01Mode-template"
                        onModeSelected: function(mode) { root.entryMode = mode }
                    }
                    ModeSegment {
                        mode: "blank"
                        stableName: "p01Mode-blank"
                        onModeSelected: function(mode) { root.entryMode = mode }
                    }
                }
            }

            Rectangle {
                id: contentPanel
                objectName: "homeContentPanel"
                Layout.fillWidth: true
                // 按真实内容收敛：有最近工程时表格随行数增高（上限内滚动），
                // 无历史时保持紧凑空态；不用全高空白框冒充工作量。
                // 高度按当前模式真实内容决定：打开模式有历史时随行数增高，无历史时紧凑入口反馈；
                // 模板/空白模式按其表单高度。不拉伸、不为空态留大框。
                Layout.preferredHeight: root.entryMode === "open" ? root.openPanelHeight
                    : root.entryMode === "template" ? root.templatePanelHeight : root.blankPanelHeight
                Layout.minimumHeight: Layout.preferredHeight
                Layout.maximumHeight: Layout.preferredHeight
                // 桌面 IDE 的主工作区是编辑器表面，不是浮在画布上的大卡片。
                // 去掉圆角与包围边框，用 1px 结构分隔线组织工具条/表头/行。
                radius: 0
                color: HyTokens.surfacePanel
                border.width: 1
                border.color: HyTokens.borderSubtle

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceLg
                    spacing: 0

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 30
                        SectionTitle {
                            label: root.entryMode === "open" ? "最近工程"
                                : root.entryMode === "template" ? "从模板创建" : "新建空白工程"
                        }
                        Text {
                            visible: root.entryMode === "open" && root.recentProjects.length > 0
                            text: "显示 " + root.displayedRecentProjects.length + " / " + root.recentProjects.length
                            color: HyTokens.textSecondary
                            font.family: HyTokens.fontFamily
                            font.pixelSize: HyTokens.fontSizeCaption
                        }
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: HyTokens.borderWidthDefault
                        Layout.bottomMargin: HyTokens.spaceSm
                        color: HyTokens.borderSubtle
                    }

                    // 工具条：主操作独立一行，左对齐；不与标题/说明挤在同一行。
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.preferredHeight: root.entryMode === "open" ? HyTokens.controlHeightLg : 0
                        visible: root.entryMode === "open"
                        Layout.bottomMargin: root.entryMode === "open" ? HyTokens.spaceSm : 0
                        spacing: HyTokens.spaceSm
                        SmallButton {
                            visible: root.entryMode === "open"
                            label: root.workbench.identity && root.workbench.identity.hasProject
                                   ? "打开其他工程文件" : "打开工程文件"
                            stableName: "p01Entry-open"
                            emphasized: true
                            onActionClicked: root.openProjectRequested()
                        }
                        TextField {
                            id: recentSearch
                            objectName: "homeRecentSearch"
                            visible: root.entryMode === "open" && root.recentProjects.length > 0
                            Layout.fillWidth: true
                            Layout.minimumWidth: 100
                            Layout.maximumWidth: 480
                            Layout.preferredHeight: 32
                            color: HyTokens.textPrimary
                            font.family: HyTokens.fontFamily
                            font.pixelSize: HyTokens.fontSizeControl
                            placeholderTextColor: HyTokens.textSecondary
                            selectByMouse: true
                            background: Rectangle {
                                radius: HyTokens.radiusSm
                                color: HyTokens.surfacePanel
                                border.width: 1
                                border.color: recentSearch.activeFocus ? HyTokens.borderFocus : HyTokens.borderStrong
                            }
                            placeholderText: "搜索工程名称或完整路径"
                            text: root.recentQuery
                            onTextChanged: root.recentQuery = text
                            Accessible.name: "搜索最近工程"
                        }
                        ComboBox {
                            id: recentRange
                            objectName: "homeRecentFilter"
                            visible: root.entryMode === "open" && root.recentProjects.length > 0
                            Layout.preferredWidth: 148
                            Layout.preferredHeight: 32
                            font.family: HyTokens.fontFamily
                            font.pixelSize: HyTokens.fontSizeControl
                            contentItem: Text {
                                text: recentRange.displayText
                                color: HyTokens.textPrimary
                                font: recentRange.font
                                leftPadding: 10
                                rightPadding: recentRange.indicator ? recentRange.indicator.width + 8 : 12
                                verticalAlignment: Text.AlignVCenter
                                elide: Text.ElideRight
                            }
                            background: Rectangle {
                                radius: HyTokens.radiusSm
                                color: HyTokens.surfacePanel
                                border.width: 1
                                border.color: recentRange.activeFocus || recentRange.popup.visible
                                              ? HyTokens.borderFocus : HyTokens.borderStrong
                            }
                            model: ["最近使用", "收藏", "失效/待核实", "全部历史"]
                            currentIndex: root.recentFilter
                            onActivated: function(index) { root.recentFilter = index }
                            Accessible.name: "最近工程范围"
                        }
                        SectionTitle {
                            visible: root.entryMode !== "open"
                            label: root.entryMode === "template" ? "选择工程模板" : "新建空白项目"
                        }
                        Item { Layout.fillWidth: true }
                    }

                    // 表头：仅当有最近工程时呈现；无历史时由下方紧凑创建入口替代，不显示空表头。
                    RowLayout {
                        visible: root.entryMode === "open" && root.displayedRecentProjects.length > 0
                        Layout.fillWidth: true
                        Layout.preferredHeight: 30
                        spacing: 12
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 24
                            color: HyTokens.fillReadOnly
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 12
                                spacing: 12
                                Text {
                                    Layout.preferredWidth: root.recentNameWidth
                                    Layout.minimumWidth: root.recentNameWidth
                                    Layout.maximumWidth: root.recentNameWidth
                                    text: "工程名称"
                                    color: HyTokens.textSecondary
                                    font.pixelSize: HyTokens.fontSizeCaption
                                    font.family: HyTokens.fontFamily
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: "工程信息 / 文件位置"
                                    color: HyTokens.textSecondary
                                    font.pixelSize: HyTokens.fontSizeCaption
                                    font.family: HyTokens.fontFamily
                                }
                                Text {
                                    Layout.preferredWidth: root.recentActionsWidth
                                    Layout.minimumWidth: root.recentActionsWidth
                                    Layout.maximumWidth: root.recentActionsWidth
                                    text: "操作"
                                    color: HyTokens.textSecondary
                                    font.pixelSize: HyTokens.fontSizeCaption
                                    font.family: HyTokens.fontFamily
                                }
                            }
                        }
                    }

                    // 打开项目：单列任务行。语义是“恢复工程会话”，不是创建，不使用无事实支撑的缩略图。
                    Flickable {
                        id: recentList
                        visible: root.entryMode === "open"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        contentWidth: width
                        contentHeight: Math.max(height, recentListContent.implicitHeight)
                        ScrollBar.vertical: ScrollBar {}

                        Item {
                            id: recentListContent
                            width: recentList.width
                            implicitHeight: recentColumn.implicitHeight + 8

                            ColumnLayout {
                                id: recentColumn
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.topMargin: 4
                                spacing: 8

                                Repeater {
                                    model: root.entryMode === "open" ? root.displayedRecentProjects : []
                                    delegate: Rectangle {
                                        id: recentRow
                                        required property var modelData
                                        property bool pathExpanded: root.duplicateRecentName(modelData)
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: root.recentRowHeight
                                        Layout.minimumHeight: root.recentRowHeight
                                        Layout.maximumHeight: root.recentRowHeight
                                        radius: 0
                                        color: modelData.available === false && !modelData.availabilityPending ? HyTokens.fillReadOnly : HyTokens.surfacePanel
                                        border.width: 0
                                        border.color: HyTokens.borderSubtle
                                        Rectangle {
                                            anchors.left: parent.left
                                            anchors.right: parent.right
                                            anchors.bottom: parent.bottom
                                            height: 1
                                            color: HyTokens.borderSubtle
                                        }

                                        Button {
                                            id: openRecentButton
                                            anchors.left: parent.left
                                            anchors.top: parent.top
                                            anchors.bottom: parent.bottom
                                            anchors.right: actionColumn.left
                                            anchors.margins: 0
                                            padding: 0
                                            leftPadding: 12
                                            rightPadding: 12
                                            hoverEnabled: true
                                            enabled: root.canOpenRecent(modelData)
                                            focusPolicy: Qt.StrongFocus
                                            objectName: "homeRecentProject"
                                            Accessible.role: Accessible.Button
                                            Accessible.name: root.displayProjectName(modelData)
                                            Accessible.description: root.projectSummary(modelData)
                                            Accessible.focusable: true
                                            onClicked: root.requestRecentOpen(modelData)
                                            background: Rectangle {
                                                color: openRecentButton.hovered ? HyTokens.surfacePanelAlt : "transparent"
                                                border.width: openRecentButton.activeFocus ? 1 : 0
                                                border.color: HyTokens.borderFocus
                                            }
                                            contentItem: RowLayout {
                                                spacing: 12
                                                ColumnLayout {
                                                    Layout.preferredWidth: root.recentNameWidth
                                                    Layout.minimumWidth: root.recentNameWidth
                                                    Layout.maximumWidth: root.recentNameWidth
                                                    spacing: HyTokens.spaceXs
                                                    Text {
                                                        Layout.fillWidth: true
                                                        text: root.displayProjectName(modelData)
                                                        color: HyTokens.textPrimary
                                                        font.pixelSize: HyTokens.fontSizeBody
                                                        font.weight: HyTokens.fontWeightTitle
                                                        font.family: HyTokens.fontFamily
                                                        elide: Text.ElideRight
                                                    }
                                                    RowLayout {
                                                        Layout.fillWidth: true
                                                        spacing: HyTokens.spaceXs
                                                        Rectangle {
                                                            Layout.preferredWidth: HyTokens.statusDotSize
                                                            Layout.preferredHeight: HyTokens.statusDotSize
                                                            radius: HyTokens.statusDotSize / 2
                                                            color: modelData.available === true ? HyTokens.stateGood
                                                                : modelData.availabilityKnown && modelData.available === false
                                                                    ? HyTokens.stateCritical : HyTokens.stateOffline
                                                        }
                                                        Text {
                                                            Layout.fillWidth: true
                                                            text: modelData.available === true ? "可打开"
                                                                : modelData.availabilityKnown && modelData.available === false
                                                                    ? "文件不可用" : "待核实"
                                                            color: modelData.availabilityKnown && modelData.available === false
                                                                ? HyTokens.stateCritical : HyTokens.textSecondary
                                                            font.pixelSize: HyTokens.fontSizeCaption
                                                            font.family: HyTokens.fontFamily
                                                            elide: Text.ElideRight
                                                        }
                                                    }
                                                }
                                                ColumnLayout {
                                                    Layout.fillWidth: true
                                                    spacing: 2
                                                    Text {
                                                        text: root.projectSummary(modelData)
                                                        color: HyTokens.textSecondary
                                                        font.pixelSize: HyTokens.fontSizeBody
                                                        font.family: HyTokens.fontFamily
                                                        Layout.fillWidth: true
                                                        elide: Text.ElideRight
                                                    }
                                                    Text {
                                                        // 最近访问时间与工程位置常驻；点击「路径」在紧凑路径与完整路径间切换。
                                                        text: root.accessText(modelData.lastAccess || modelData.accessedAt || modelData.lastAccessed || modelData.mtime)
                                                              + "　·　" + (!modelData.path ? "历史路径未核实"
                                                                          : recentRow.pathExpanded ? String(modelData.path)
                                                                          : root.compactPath(modelData.path))
                                                        color: HyTokens.textSecondary
                                                        font.pixelSize: HyTokens.fontSizeCaption
                                                        font.family: HyTokens.fontCodeFamily
                                                        Layout.fillWidth: true
                                                        elide: Text.ElideMiddle
                                                    }
                                                }
                                            }
                                        }

                                        RowLayout {
                                            id: actionColumn
                                            anchors.right: parent.right
                                            anchors.top: parent.top
                                            anchors.bottom: parent.bottom
                                            anchors.rightMargin: 8
                                            width: root.recentActionsWidth
                                            spacing: HyTokens.spaceXs
                                            Item { Layout.fillWidth: true }
                                            Button {
                                                id: recentOpenAction
                                                objectName: "homeRecentOpenAction"
                                                visible: root.canOpenRecent(modelData)
                                                enabled: visible
                                                Layout.preferredWidth: modelData.available ? 56 : 82
                                                Layout.preferredHeight: 32
                                                Layout.maximumHeight: 32
                                                Layout.alignment: Qt.AlignVCenter
                                                padding: 0
                                                hoverEnabled: true
                                                focusPolicy: Qt.StrongFocus
                                                text: modelData.available ? "打开" : "核实并打开"
                                                Accessible.role: Accessible.Button
                                                Accessible.name: text + " " + root.displayProjectName(modelData)
                                                Accessible.description: root.projectSummary(modelData)
                                                onClicked: root.requestRecentOpen(modelData)
                                                background: Rectangle {
                                                    radius: HyTokens.radiusSm
                                                    color: recentOpenAction.hovered || recentOpenAction.activeFocus
                                                           ? HyTokens.surfacePanelAlt : HyTokens.surfacePanel
                                                    border.width: recentOpenAction.activeFocus ? 2 : 1
                                                    border.color: recentOpenAction.activeFocus ? HyTokens.borderFocus : HyTokens.brandPrimary
                                                }
                                                contentItem: Text {
                                                    text: recentOpenAction.text
                                                    color: HyTokens.brandPrimary
                                                    font.pixelSize: HyTokens.fontSizeControl
                                                    font.family: HyTokens.fontFamily
                                                    verticalAlignment: Text.AlignVCenter
                                                    horizontalAlignment: Text.AlignHCenter
                                                    elide: Text.ElideRight
                                                }
                                            }
                                            Button {
                                                id: pathToggle
                                                visible: !!modelData.path
                                                Layout.preferredWidth: 64
                                                Layout.fillHeight: true
                                                padding: 0
                                                objectName: "homeRecentPathToggle"
                                                text: recentRow.pathExpanded ? "简略路径" : "完整路径"
                                                enabled: String(modelData.path || "").length > 0
                                                Accessible.role: Accessible.Button
                                                Accessible.name: text
                                                Accessible.focusable: true
                                                onClicked: recentRow.pathExpanded = !recentRow.pathExpanded
                                                background: Rectangle {
                                                    color: pathToggle.hovered || pathToggle.activeFocus ? HyTokens.surfacePanelAlt : "transparent"
                                                    border.width: pathToggle.activeFocus ? 1 : 0
                                                    border.color: HyTokens.borderFocus
                                                }
                                                contentItem: Text {
                                                    text: pathToggle.text
                                                    color: HyTokens.textSecondary
                                                    font.pixelSize: HyTokens.fontSizeCaption
                                                    font.family: HyTokens.fontFamily
                                                    horizontalAlignment: Text.AlignHCenter
                                                    verticalAlignment: Text.AlignVCenter
                                                }
                                            }
                                            Button {
                                                id: favoriteRecentAction
                                                objectName: "homeRecentFavorite"
                                                visible: !!modelData.recordKey
                                                Layout.preferredWidth: 64
                                                Layout.fillHeight: true
                                                padding: 0
                                                text: modelData.favorite ? "取消收藏" : "收藏"
                                                Accessible.name: text + " " + root.displayProjectName(modelData)
                                                hoverEnabled: true
                                                focusPolicy: Qt.StrongFocus
                                                background: Rectangle {
                                                    color: favoriteRecentAction.hovered || favoriteRecentAction.activeFocus ? HyTokens.surfacePanelAlt : "transparent"
                                                    border.width: favoriteRecentAction.activeFocus ? 1 : 0
                                                    border.color: HyTokens.borderFocus
                                                }
                                                contentItem: Text {
                                                    text: favoriteRecentAction.text
                                                    color: HyTokens.textSecondary
                                                    font.family: HyTokens.fontFamily
                                                    font.pixelSize: HyTokens.fontSizeCaption
                                                    horizontalAlignment: Text.AlignHCenter
                                                    verticalAlignment: Text.AlignVCenter
                                                    elide: Text.ElideRight
                                                }
                                                onClicked: root.recentFavoriteRequested(String(modelData.recordKey), !modelData.favorite)
                                            }
                                            Button {
                                                id: removeRecentAction
                                                objectName: "homeRecentRemove"
                                                visible: !!modelData.recordKey && modelData.available === false
                                                    && modelData.availabilityKnown === true && !!modelData.path
                                                Layout.preferredWidth: 64
                                                Layout.fillHeight: true
                                                padding: 0
                                                text: "移除记录"
                                                Accessible.name: "移除失效历史记录（不删除工程文件）"
                                                hoverEnabled: true
                                                focusPolicy: Qt.StrongFocus
                                                background: Rectangle {
                                                    color: removeRecentAction.hovered || removeRecentAction.activeFocus ? HyTokens.surfacePanelAlt : "transparent"
                                                    border.width: removeRecentAction.activeFocus ? 1 : 0
                                                    border.color: HyTokens.borderFocus
                                                }
                                                contentItem: Text {
                                                    text: removeRecentAction.text
                                                    color: HyTokens.textSecondary
                                                    font.family: HyTokens.fontFamily
                                                    font.pixelSize: HyTokens.fontSizeCaption
                                                    horizontalAlignment: Text.AlignHCenter
                                                    verticalAlignment: Text.AlignVCenter
                                                    elide: Text.ElideRight
                                                }
                                                onClicked: root.removeRecentRequested(String(modelData.recordKey))
                                            }
                                        }
                                    }
                                }

                                Text {
                                    visible: root.recentProjects.length > 0 && root.displayedRecentProjects.length === 0
                                    Layout.fillWidth: true
                                    Layout.topMargin: HyTokens.spaceMd
                                    text: root.recentQuery.length > 0 ? "没有匹配的历史记录，可直接打开工程文件。"
                                        : "本范围没有历史记录，可切换到其他范围或直接打开工程文件。"
                                    color: HyTokens.textSecondary
                                    font.family: HyTokens.fontFamily
                                    font.pixelSize: HyTokens.fontSizeCaption
                                    wrapMode: Text.WordWrap
                                }
                                // 无历史时不再显示空表头+120高禁用空框，直接给可操作的创建入口。
                                RowLayout {
                                    visible: root.recentProjects.length === 0
                                    Layout.fillWidth: true
                                    Layout.topMargin: HyTokens.spaceMd
                                    spacing: HyTokens.spaceSm
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: HyTokens.spaceXs
                                        Text {
                                            Layout.fillWidth: true
                                            text: "没有最近工程"
                                            color: HyTokens.textPrimary
                                            font.family: HyTokens.fontFamily
                                            font.pixelSize: HyTokens.fontSizeBody
                                            font.weight: HyTokens.fontWeightTitle
                                        }
                                        Text {
                                            Layout.fillWidth: true
                                            text: "打开已有 .hy 文件，或从模板 / 空白工程开始。"
                                            color: HyTokens.textSecondary
                                            font.pixelSize: HyTokens.fontSizeCaption
                                            font.family: HyTokens.fontFamily
                                            elide: Text.ElideRight
                                        }
                                    }
                                    SmallButton {
                                        label: "从模板创建"
                                        stableName: "homeEmptyCreateTemplate"
                                        onActionClicked: { root.entryMode = "template" }
                                    }
                                    SmallButton {
                                        label: "新建空白项目"
                                        stableName: "homeEmptyCreateBlank"
                                        emphasized: true
                                        onActionClicked: { root.entryMode = "blank" }
                                    }
                                }
                            }
                        }
                    }

                    // 模板模式：只显示命名、模板列表和创建动作。
                    ColumnLayout {
                        visible: root.entryMode === "template"
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignTop
                        spacing: 10
                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "项目名称"
                                color: HyTokens.textPrimary
                                font.pixelSize: HyTokens.fontSizeBody
                                font.family: HyTokens.fontFamily
                            }
                            TextField {
                                id: templateNameField
                                objectName: "homeTemplateNameField"
                                Layout.fillWidth: true
                                Layout.maximumWidth: 560
                                Layout.preferredHeight: HyTokens.controlHeightLg
                                font.family: HyTokens.fontFamily
                                font.pixelSize: HyTokens.fontSizeBody
                                color: HyTokens.textPrimary
                                text: root.draftName
                                placeholderText: "输入工程名称"
                                selectByMouse: true
                                onTextChanged: root.draftName = text
                                background: Rectangle {
                                    radius: HyTokens.radiusSm
                                    color: HyTokens.surfacePanel
                                    border.width: 1
                                    border.color: parent.activeFocus ? HyTokens.borderFocus : HyTokens.borderStrong
                                }
                            }
                            Item { Layout.fillWidth: true }
                        }
                        Repeater {
                            model: root.entryMode === "template" ? root.templates : []
                            delegate: Rectangle {
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.preferredHeight: 58
                                radius: HyTokens.radiusSm
                                color: templateRowHover.hovered ? HyTokens.surfacePanelAlt : HyTokens.fillReadOnly
                                border.width: 1
                                border.color: HyTokens.borderSubtle
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2
                                        Text {
                                            text: String(modelData.label || "工程模板")
                                            color: HyTokens.textPrimary
                                            font.pixelSize: HyTokens.fontSizeControl
                                            font.weight: HyTokens.fontWeightControl
                                            font.family: HyTokens.fontFamily
                                            Layout.fillWidth: true
                                            elide: Text.ElideRight
                                        }
                                        Text {
                                            text: String(modelData.description || "创建独立可编辑工程")
                                            color: HyTokens.textSecondary
                                            font.pixelSize: HyTokens.fontSizeCaption
                                            font.family: HyTokens.fontFamily
                                            Layout.fillWidth: true
                                            elide: Text.ElideRight
                                        }
                                    }
                                    SmallButton {
                                        label: "创建"
                                        stableName: "homeTemplateCreate"
                                        emphasized: true
                                        onActionClicked: root.createFromTemplateRequested(modelData.key,
                                            templateNameField.text.trim() || String(modelData.label || "模板工程"))
                                    }
                                }
                                HoverHandler { id: templateRowHover }
                            }
                        }
                        Text {
                            visible: root.templates.length === 0
                            text: "未找到随程序提供的工程模板。"
                            color: HyTokens.stateWarning
                            font.pixelSize: HyTokens.fontSizeCaption
                            font.family: HyTokens.fontFamily
                        }
                    }

                    // 空白模式：只显示命名和一个直接创建动作。
                    ColumnLayout {
                        visible: root.entryMode === "blank"
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignTop
                        spacing: 10
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10
                            Text {
                                text: "项目名称"
                                color: HyTokens.textPrimary
                                font.pixelSize: HyTokens.fontSizeBody
                                font.family: HyTokens.fontFamily
                            }
                            TextField {
                                id: blankNameField
                                objectName: "homeBlankNameField"
                                Layout.fillWidth: true
                                Layout.maximumWidth: 560
                                font.family: HyTokens.fontFamily
                                font.pixelSize: HyTokens.fontSizeBody
                                color: HyTokens.textPrimary
                                Layout.preferredHeight: 36
                                text: root.draftName
                                placeholderText: "输入工程名称"
                                selectByMouse: true
                                onTextChanged: root.draftName = text
                                background: Rectangle {
                                    radius: HyTokens.radiusSm
                                    color: HyTokens.surfacePanel
                                    border.width: 1
                                    border.color: parent.activeFocus ? HyTokens.borderFocus : HyTokens.borderStrong
                                }
                            }
                            SmallButton {
                                label: "创建空白项目"
                                stableName: "homeCreateBlank"
                                emphasized: true
                                onActionClicked: root.createBlankProjectRequested(blankNameField.text.trim() || "未命名工程")
                            }
                            Item { Layout.fillWidth: true }
                        }
                        Text {
                            Layout.fillWidth: true
                            text: "创建后进入工程概览；随后可添加模型、画面和数据源。"
                            color: HyTokens.textSecondary
                            font.pixelSize: HyTokens.fontSizeBody
                            font.family: HyTokens.fontFamily
                        }
                    }
                }
            }
        }
    }
}
