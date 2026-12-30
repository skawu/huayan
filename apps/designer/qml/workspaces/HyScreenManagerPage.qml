pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Huayan.DesignSystem 1.0

Rectangle {
    id: root
    color: HyTokens.surfacePanel
    property var hostShell: null
    property string selectedId: ""
    property string feedback: ""
    property string searchQuery: ""
    property var selectedIds: []
    property string sortKey: "title"
    property bool sortAscending: true
    property var deletionIntent: null
    onSelectedIdsChanged: root.invalidateDeletionIntent()
    onSearchQueryChanged: root.invalidateDeletionIntent()
    onHasProjectChanged: root.invalidateDeletionIntent()
    onSelectedIdChanged: {
        // 页面管理的选择是工作台共享事实：写回 Shell 后，左侧资源树与右侧检查器同步。
        root.invalidateDeletionIntent()
        if (root.selectedId && hostShell && "activeScreenId" in hostShell && hostShell.activeScreenId !== root.selectedId)
            hostShell.activeScreenId = root.selectedId
    }
    readonly property bool hasProject: !!(hostShell && hostShell.projectReady
                                         && projectDocumentController.hasEditingSession)
    readonly property var pages: {
        if (!root.hasProject) return []
        const doc = projectDocumentController.editingDocument || {}
        const source = ((doc.project || {}).pages) || []
        const result = []
        for (let i = 0; i < source.length; ++i) result.push(source[i])
        return result
    }
    readonly property string entryPageId: {
        const doc = hasProject ? projectDocumentController.editingDocument : {}
        return String((doc.project || {}).entryPageId || "")
    }
    readonly property var filteredPages: {
        const query = String(root.searchQuery || "").trim().toLocaleLowerCase()
        const source = root.pages || []
        const result = []
        for (let i = 0; i < source.length; ++i) {
            const page = source[i]
            if (!query || root.pageTitle(page).toLocaleLowerCase().indexOf(query) >= 0)
                result.push(page)
        }
        const key = root.sortKey || "title"
        const sign = root.sortAscending ? 1 : -1
        const entryId = root.entryPageId || ""
        result.sort(function (a, b) {
            let av, bv
            if (key === "objects") {
                av = (((a || {}).items) || []).length
                bv = (((b || {}).items) || []).length
            } else if (key === "entry") {
                av = (a && a.id === entryId) ? 1 : 0
                bv = (b && b.id === entryId) ? 1 : 0
            } else {
                av = root.pageTitle(a)
                bv = root.pageTitle(b)
            }
            if (av < bv) return -1 * sign
            if (av > bv) return 1 * sign
            return 0
        })
        return result
    }
    function pageTitle(page) { return page ? String(page.title || page.id || "未命名画面") : "" }
    function pageObjectCount(page) { return page ? ((page.items || []).length) : 0 }
    function toggleSort(key) {
        if (root.sortKey === key) root.sortAscending = !root.sortAscending
        else { root.sortKey = key; root.sortAscending = true }
    }
    function selectOnly(id) {
        const key = String(id || "")
        root.selectedIds = key ? [key] : []
        root.selectedId = key
    }
    function toggleSelection(id) {
        const key = String(id || "")
        const next = root.selectedIds.slice()
        const idx = next.indexOf(key)
        if (idx >= 0) next.splice(idx, 1)
        else next.push(key)
        root.selectedIds = next
        root.selectedId = next.length > 0 ? next[next.length - 1] : ""
    }
    function openPageInCanvas() {
        const page = root.selectedPage()
        if (page && root.hostShell)
            root.hostShell.navigateTo("screen.canvas", { screenId: page.id })
    }
    function selectedPage() {
        const list = root.filteredPages || []
        if (!root.selectedId || root.selectedIds.length !== 1 || root.selectedIds[0] !== root.selectedId)
            return null
        const matches = list.filter(function(page) { return page && page.id === root.selectedId })
        return matches.length === 1 ? matches[0] : null
    }
    function canChange() {
        if (!hasProject || !hostShell.currentProjectFilePath) {
            feedback = "请先通过顶部新建或打开工程"
            return false
        }
        if (hostShell.projectDirty) {
            feedback = "工程有未保存修改，请先保存工程，再操作画面"
            return false
        }
        return true
    }
    function saveChange(note) {
        const feedbackKey = hostShell.projectFeedbackKey
        const ctrl = projectDocumentController
        if (!ctrl.saveEditingProject(hostShell.currentProjectFilePath)) {
            hostShell.projectDirty = true
            feedback = "保存失败：" + (ctrl.lastError || "写入工程文件失败")
            return false
        }
        const source = (ctrl.editingDocument.project || {}).pages || []
        const current = []
        for (let i = 0; i < source.length; ++i) current.push(source[i])
        hostShell._loadedPages = current
        hostShell._loadedPagesProjectId = hostShell.currentProject.projectId
        hostShell._canvasLoadedProjectId = ""
        hostShell.projectDirty = false
        hostShell.refreshProjectStructure()
        hostShell.showProjectStatus(note, feedbackKey)
        feedback = note
        return true
    }
    function addPage() {
        if (!canChange()) return
        const title = newPageName.text.trim() || ("新页面 " + (pages.length + 1))
        const result = projectDocumentController.addEditingPage(
            title, projectDocumentController.editingRevision)
        if (!result || !result.id) {
            feedback = projectDocumentController.lastError || "创建画面失败"
            return
        }
        selectOnly(result.id)
        if (saveChange("已创建并保存：" + title)) {
            newPageName.clear()
            root.searchQuery = "" // make the newly selected page visible
        }
    }
    function renamePage() {
        if (!canChange()) return
        const page = selectedPage()
        if (!page) return
        const newTitle = renameField.text.trim()
        if (!projectDocumentController.renameEditingPage(
                page.id, newTitle, projectDocumentController.editingRevision)) {
            feedback = projectDocumentController.lastError || "重命名失败"
            return
        }
        saveChange("已保存画面名称：" + newTitle)
    }
    function changeEntry() {
        if (!canChange()) return
        const page = selectedPage()
        if (!page) return
        if (!projectDocumentController.setEditingEntryPage(
                page.id, projectDocumentController.editingRevision)) {
            feedback = projectDocumentController.lastError || "设置起始画面失败"
            return
        }
        saveChange("已设为起始画面：" + pageTitle(page))
    }
    function invalidateDeletionIntent() {
        if (!root.deletionIntent) return
        root.deletionIntent = null
        if (deleteDialog.visible) deleteDialog.close()
    }
    function requestDeletePage() {
        if (!canChange() || root.pages.length <= 1) return
        const page = selectedPage()
        const projectId = String((hostShell.currentProject || {}).projectId || "")
        if (!page || !projectId) return
        root.deletionIntent = {
            pageId: String(page.id), title: root.pageTitle(page),
            projectId: projectId, filePath: String(hostShell.currentProjectFilePath || ""),
            revision: projectDocumentController.editingRevision
        }
        deleteDialog.open()
    }
    function deletePage(intent) {
        if (!canChange()) return
        const page = selectedPage()
        if (!intent || !page || String(page.id) !== intent.pageId
                || String((hostShell.currentProject || {}).projectId || "") !== intent.projectId
                || String(hostShell.currentProjectFilePath || "") !== intent.filePath
                || projectDocumentController.editingRevision !== intent.revision) {
            feedback = "画面或工程已变化，请重新选择并确认删除"
            return
        }
        if (!projectDocumentController.removeEditingPage(intent.pageId, intent.revision)) {
            feedback = projectDocumentController.lastError || "删除画面失败"
            return
        }
        selectOnly("")
        saveChange("已删除画面并保存")
    }
    Connections {
        target: projectDocumentController
        function onEditingDocumentChanged() { root.invalidateDeletionIntent() }
        function onEditingRevisionChanged() { root.invalidateDeletionIntent() }
    }
    Connections {
        target: root.hostShell
        function onCurrentProjectChanged() { root.invalidateDeletionIntent() }
        function onCurrentProjectFilePathChanged() { root.invalidateDeletionIntent() }
        function onProjectReadyChanged() { root.invalidateDeletionIntent() }
    }
    // 复制画面：经唯一 Authority 复制页面尺寸/图元/Binding，重新分配页面与图元身份，
    // 不覆盖默认画面；随后保存到当前 .hy，使复制结果在重开后真实存在。
    function duplicatePage() {
        if (!canChange()) return
        const page = selectedPage()
        if (!page) return
        const result = projectDocumentController.duplicateEditingPage(
            page.id, projectDocumentController.editingRevision)
        if (!result || !result.id) {
            feedback = projectDocumentController.lastError || "复制画面失败"
            return
        }
        selectOnly(result.id)
        if (saveChange("已复制画面并保存：" + (result.title || result.id)))
            root.searchQuery = "" // 让新复制的画面可见
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyTokens.spaceMd
        spacing: HyTokens.spaceSm

        // 桌面 IDE 工具栏：一组操作、一组筛选；禁用时给出原因而不是静默不可点。
        RowLayout {
            Layout.fillWidth: true
            spacing: HyTokens.spaceXs
            TextField {
                id: newPageName
                enabled: root.hasProject && !hostShell.projectDirty
                Layout.preferredWidth: 180
                Layout.preferredHeight: HyTokens.controlHeightMd
                placeholderText: "新画面名称"
                ToolTip.visible: hovered && !enabled
                ToolTip.text: !root.hasProject ? "先打开或新建工程" : "工程有未保存修改，先保存"
            }
            Button {
                text: "新建画面"
                enabled: newPageName.enabled
                Layout.preferredHeight: HyTokens.controlHeightMd
                ToolTip.visible: hovered && !enabled
                ToolTip.text: !root.hasProject ? "先打开或新建工程" : "工程有未保存修改，先保存"
                onClicked: root.addPage()
            }
            Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: HyTokens.controlHeightMd; color: HyTokens.borderSubtle }
            Button {
                text: "在画布中打开"
                enabled: root.hasProject && !!root.selectedPage()
                Layout.preferredHeight: HyTokens.controlHeightMd
                ToolTip.visible: hovered && !enabled
                ToolTip.text: "先选择一个画面（双击行也可打开）"
                onClicked: root.openPageInCanvas()
            }
            Button {
                text: "复制"
                enabled: root.hasProject && !!root.selectedPage() && !hostShell.projectDirty
                Layout.preferredHeight: HyTokens.controlHeightMd
                ToolTip.visible: hovered && !enabled
                ToolTip.text: "先选择画面；工程有未保存修改时先保存"
                onClicked: root.duplicatePage()
            }
            Button {
                text: "删除"
                enabled: root.hasProject && !!root.selectedPage() && root.pages.length > 1 && !hostShell.projectDirty
                Layout.preferredHeight: HyTokens.controlHeightMd
                ToolTip.visible: hovered && !enabled
                ToolTip.text: root.pages.length <= 1 ? "工程必须保留至少一个画面" : "先选择画面；工程有未保存修改时先保存"
                onClicked: root.requestDeletePage()
            }
            Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: HyTokens.controlHeightMd; color: HyTokens.borderSubtle }
            TextField {
                id: searchField
                enabled: root.hasProject
                Layout.fillWidth: true
                Layout.preferredHeight: HyTokens.controlHeightMd
                placeholderText: "筛选画面（Ctrl+F）"
                text: root.searchQuery
                onTextEdited: root.searchQuery = text
                ToolTip.visible: hovered && !enabled
                ToolTip.text: "先打开或新建工程"
            }
            Button {
                text: "打开工程"
                visible: !root.hasProject
                Layout.preferredHeight: HyTokens.controlHeightMd
                onClicked: { if (root.hostShell) root.hostShell.requestOpenProjectFile() }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: HyTokens.spaceSm

            // 表格：列头可排序，行支持复选多选、单选、双击打开、右键菜单。
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                border.width: 1
                border.color: HyTokens.borderSubtle
                color: HyTokens.surfacePanel
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: HyTokens.controlHeightSm
                        color: HyTokens.surfacePanelAlt
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: HyTokens.spaceSm
                            anchors.rightMargin: HyTokens.spaceSm
                            spacing: 0
                            Item { Layout.preferredWidth: 32 }
                            Button {
                                text: "画面名称" + (root.sortKey === "title" ? (root.sortAscending ? "  ↑" : "  ↓") : "")
                                flat: true
                                Layout.preferredWidth: 300
                                Layout.fillHeight: true
                                onClicked: root.toggleSort("title")
                            }
                            Button {
                                text: "对象数" + (root.sortKey === "objects" ? (root.sortAscending ? "  ↑" : "  ↓") : "")
                                flat: true
                                Layout.preferredWidth: 96
                                Layout.fillHeight: true
                                onClicked: root.toggleSort("objects")
                            }
                            Button {
                                text: "起始" + (root.sortKey === "entry" ? (root.sortAscending ? "  ↑" : "  ↓") : "")
                                flat: true
                                Layout.preferredWidth: 80
                                Layout.fillHeight: true
                                onClicked: root.toggleSort("entry")
                            }
                            Item { Layout.fillWidth: true }
                        }
                    }
                    ListView {
                        id: pageTable
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: root.filteredPages
                        delegate: Rectangle {
                            id: pageRow
                            required property var modelData
                            readonly property bool active: root.selectedId === pageRow.modelData.id
                            readonly property bool checked: root.selectedIds.indexOf(pageRow.modelData.id) >= 0
                            width: ListView.view.width
                            height: HyTokens.controlHeightLg
                            color: active ? HyTokens.selectionBackground : (rowHover.hovered ? HyTokens.surfacePanelAlt : HyTokens.surfacePanel)
                            Rectangle {
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.bottom: parent.bottom
                                height: 1
                                color: HyTokens.borderSubtle
                            }
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: HyTokens.spaceSm
                                anchors.rightMargin: HyTokens.spaceSm
                                spacing: 0
                                CheckBox {
                                    checked: pageRow.checked
                                    Layout.preferredWidth: 32
                                    Layout.fillHeight: true
                                    indicator.width: HyTokens.iconSizeSm
                                    indicator.height: HyTokens.iconSizeSm
                                    onToggled: root.toggleSelection(pageRow.modelData.id)
                                }
                                Text {
                                    text: root.pageTitle(pageRow.modelData)
                                    Layout.preferredWidth: 300
                                    color: HyTokens.selectedForeground(pageRow.active, HyTokens.textPrimary)
                                    font.pixelSize: HyTokens.fontSizeControl
                                    font.family: HyTokens.fontFamily
                                    elide: Text.ElideRight
                                }
                                Text {
                                    text: String(root.pageObjectCount(pageRow.modelData))
                                    Layout.preferredWidth: 96
                                    color: HyTokens.selectedForeground(pageRow.active, HyTokens.textSecondary)
                                    font.pixelSize: HyTokens.fontSizeControl
                                    font.family: HyTokens.fontFamily
                                }
                                Text {
                                    text: pageRow.modelData.id === root.entryPageId ? "起始画面" : ""
                                    Layout.preferredWidth: 80
                                    color: HyTokens.selectedForeground(pageRow.active, HyTokens.stateGood)
                                    font.pixelSize: HyTokens.fontSizeCaption
                                    font.family: HyTokens.fontFamily
                                }
                                Item { Layout.fillWidth: true }
                            }
                            HoverHandler { id: rowHover }
                            TapHandler {
                                acceptedButtons: Qt.LeftButton
                                onTapped: root.selectOnly(pageRow.modelData.id)
                                onDoubleTapped: {
                                    root.selectOnly(pageRow.modelData.id)
                                    root.openPageInCanvas()
                                }
                            }
                            TapHandler {
                                acceptedButtons: Qt.RightButton
                                onTapped: {
                                    root.selectOnly(pageRow.modelData.id)
                                    pageMenu.popup()
                                }
                            }
                        }
                        ScrollBar.vertical: ScrollBar {}
                        Text {
                            anchors.centerIn: parent
                            visible: root.filteredPages.length === 0
                            text: !root.hasProject ? "请先打开工程"
                                  : root.pages.length === 0 ? "暂无画面，点击新建画面"
                                  : "没有匹配的画面"
                            color: HyTokens.textSecondary
                            font.family: HyTokens.fontFamily
                            font.pixelSize: HyTokens.fontSizeBody
                        }
                    }
                }
                Menu {
                    id: pageMenu
                    MenuItem {
                        text: "在画布中打开"
                        onTriggered: root.openPageInCanvas()
                    }
                    MenuItem {
                        text: "重命名（F2）"
                        onTriggered: renameField.forceActiveFocus()
                    }
                    MenuItem {
                        text: "复制画面"
                        onTriggered: root.duplicatePage()
                    }
                    MenuItem {
                        text: "设为起始画面"
                        enabled: root.selectedPage() && root.selectedPage().id !== root.entryPageId
                        onTriggered: root.changeEntry()
                    }
                    MenuSeparator {}
                    MenuItem {
                        text: "删除画面"
                        enabled: root.pages.length > 1 && !!root.selectedPage() && !hostShell.projectDirty
                        onTriggered: root.requestDeletePage()
                    }
                }
            }

            // 分组属性检查器：不再是无差别竖排按钮。
            Rectangle {
                Layout.preferredWidth: 292
                Layout.fillHeight: true
                color: HyTokens.surfacePanel
                border.width: 1
                border.color: HyTokens.borderSubtle
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: HyTokens.spaceMd
                    spacing: HyTokens.spaceSm
                    Text {
                        text: "画面属性"
                        color: HyTokens.textPrimary
                        font.pixelSize: HyTokens.fontSizePanelTitle
                        font.weight: HyTokens.fontWeightTitle
                        font.family: HyTokens.fontFamily
                    }
                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: HyTokens.borderSubtle }
                    Text {
                        text: "基本信息"
                        color: HyTokens.textSecondary
                        font.pixelSize: HyTokens.fontSizeCaption
                        font.family: HyTokens.fontFamily
                    }
                    Text {
                        Layout.fillWidth: true
                        text: root.selectedIds.length > 1 ? "已选中 " + root.selectedIds.length + " 个画面"
                              : (root.selectedPage() ? "已选中 1 个画面" : "未选择可见画面")
                        color: HyTokens.textSecondary
                        font.pixelSize: HyTokens.fontSizeCaption
                        font.family: HyTokens.fontFamily
                    }
                    TextField {
                        id: renameField
                        Layout.fillWidth: true
                        Layout.preferredHeight: HyTokens.controlHeightMd
                        font.pixelSize: HyTokens.fontSizeControl
                        font.family: HyTokens.fontFamily
                        enabled: root.hasProject && !!root.selectedPage() && !hostShell.projectDirty
                        text: root.pageTitle(root.selectedPage())
                        Keys.onReturnPressed: root.renamePage()
                    }
                    Button {
                        text: "应用名称"
                        Layout.fillWidth: true
                        Layout.preferredHeight: HyTokens.controlHeightMd
                        enabled: renameField.enabled && renameField.text.trim().length > 0
                        onClicked: root.renamePage()
                    }
                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: HyTokens.borderSubtle }
                    Text {
                        text: "画面操作"
                        color: HyTokens.textSecondary
                        font.pixelSize: HyTokens.fontSizeCaption
                        font.family: HyTokens.fontFamily
                    }
                    Button {
                        text: "在画布中打开"
                        Layout.fillWidth: true
                        Layout.preferredHeight: HyTokens.controlHeightMd
                        enabled: root.hasProject && !!root.selectedPage()
                        onClicked: root.openPageInCanvas()
                    }
                    Button {
                        text: "设为起始画面"
                        Layout.fillWidth: true
                        Layout.preferredHeight: HyTokens.controlHeightMd
                        enabled: root.hasProject && !!root.selectedPage()
                                && root.selectedPage().id !== root.entryPageId && !hostShell.projectDirty
                        onClicked: root.changeEntry()
                    }
                    Button {
                        text: "复制画面"
                        Layout.fillWidth: true
                        Layout.preferredHeight: HyTokens.controlHeightMd
                        enabled: root.hasProject && !!root.selectedPage() && !hostShell.projectDirty
                        onClicked: root.duplicatePage()
                    }
                    Item { Layout.fillWidth: true; Layout.fillHeight: true }
                }
            }
        }

        Text {
            Layout.fillWidth: true
            text: root.feedback
            visible: root.feedback.length > 0
            color: HyTokens.textSecondary
            font.pixelSize: HyTokens.fontSizeCaption
            font.family: HyTokens.fontFamily
            wrapMode: Text.WordWrap
        }
    }
    Dialog {
        id: deleteDialog
        modal: true
        anchors.centerIn: parent
        title: "确认删除画面"
        standardButtons: Dialog.Yes | Dialog.No
        Text { text: root.deletionIntent ? "删除画面“" + root.deletionIntent.title + "”及其全部对象？" : "删除目标已失效" }
        onAccepted: {
            const intent = root.deletionIntent
            root.deletionIntent = null
            root.deletePage(intent)
        }
        onRejected: root.deletionIntent = null
    }
}
