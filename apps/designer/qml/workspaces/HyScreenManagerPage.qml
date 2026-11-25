pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

Rectangle {
    id: root
    color: HyDesignerPageTheme.bgLight
    property var hostShell: null
    property string selectedId: ""
    property string feedback: ""
    onSelectedIdChanged: {
        if (!renameField.activeFocus)
            renameField.text = root.pageTitle(root.selectedPage())
    }
    onPagesChanged: {
        if (!renameField.activeFocus)
            renameField.text = root.pageTitle(root.selectedPage())
    }
    onFilteredPagesChanged: {
        if (!renameField.activeFocus)
            renameField.text = root.pageTitle(root.selectedPage())
    }
    readonly property bool hasProject: !!(hostShell && hostShell.projectReady
                                         && projectDocumentController.hasEditingSession)
    readonly property var pages: {
        if (!hasProject) return []
        const doc = projectDocumentController.editingDocument || {}
        const source = (doc.project || {}).pages || []
        const result = []
        for (let i = 0; i < source.length; ++i) result.push(source[i])
        return result
    }
    readonly property string entryPageId: {
        const doc = hasProject ? projectDocumentController.editingDocument : {}
        return String((doc.project || {}).entryPageId || "")
    }
    readonly property var filteredPages: {
        const query = searchField.text.trim().toLocaleLowerCase()
        if (!query) return pages
        return pages.filter(function (page) {
            return pageTitle(page).toLocaleLowerCase().indexOf(query) >= 0
        })
    }
    function pageTitle(page) { return page ? String(page.title || page.id || "未命名画面") : "" }
    function selectedPage() {
        // Actions must target a visible page. When a search has no matches,
        // do not silently rename or delete the hidden first page.
        for (let i = 0; i < filteredPages.length; ++i)
            if (filteredPages[i].id === selectedId) return filteredPages[i]
        return filteredPages.length ? filteredPages[0] : null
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
        hostShell.showStatus(note)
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
        selectedId = result.id
        if (saveChange("已创建并保存：" + title)) {
            newPageName.clear()
            searchField.clear() // make the newly selected page visible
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
    function deletePage() {
        if (!canChange()) return
        const page = selectedPage()
        if (!page) return
        if (!projectDocumentController.removeEditingPage(
                page.id, projectDocumentController.editingRevision)) {
            feedback = projectDocumentController.lastError || "删除画面失败"
            return
        }
        selectedId = ""
        saveChange("已删除画面并保存")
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
        selectedId = result.id
        if (saveChange("已复制画面并保存：" + (result.title || result.id)))
            searchField.clear() // 让新复制的画面可见
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: HyDesignerPageTheme.marginPage + 6
        spacing: HyDesignerPageTheme.spacingMd
        Text {
            text: "页面管理"
            font.pixelSize: 18
            font.bold: true
            color: HyDesignerPageTheme.textPrimary
        }
        Text {
            Layout.fillWidth: true
            text: root.hasProject
                ? "管理当前工程的真实画面。修改会保存到当前 .hy 工程文件。"
                : "当前未打开工程。请先点击顶部的“新建”或“打开”。"
            font.pixelSize: 12
            color: HyDesignerPageTheme.textSecondary
            wrapMode: Text.WordWrap
        }
        RowLayout {
            Layout.fillWidth: true
            TextField {
                id: newPageName
                enabled: root.hasProject
                Layout.preferredWidth: 210
                placeholderText: "新画面名称"
            }
            Button {
                text: "新建画面"
                enabled: root.hasProject
                onClicked: root.addPage()
            }
            TextField {
                id: searchField
                enabled: root.hasProject
                Layout.fillWidth: true
                placeholderText: "搜索当前工程画面"
            }
            Button {
                text: "打开工程"
                visible: !root.hasProject
                onClicked: { if (root.hostShell) root.hostShell.requestOpenProjectFile() }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: HyDesignerPageTheme.spacingMd
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: HyDesignerPageTheme.radiusLg
                border.color: HyDesignerPageTheme.borderLight
                color: HyDesignerPageTheme.panelLight
                ListView {
                    anchors.fill: parent
                    anchors.margins: 8
                    clip: true
                    spacing: 4
                    model: root.filteredPages
                    delegate: Rectangle {
                        id: itemRow
                        required property var modelData
                        readonly property bool active: root.selectedPage()
                            && modelData.id === root.selectedPage().id
                        width: ListView.view.width
                        height: 52
                        radius: HyDesignerPageTheme.radiusSm
                        color: active ? HyDesignerPageTheme.tableRowHover : HyDesignerPageTheme.bgLight
                        border.color: active ? HyDesignerPageTheme.primaryBlue : HyDesignerPageTheme.borderLight
                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            Text {
                                text: root.pageTitle(itemRow.modelData)
                                Layout.fillWidth: true
                                font.pixelSize: 13
                                color: HyDesignerPageTheme.textPrimary
                                elide: Text.ElideRight
                            }
                            Text {
                                text: itemRow.modelData.id === root.entryPageId ? "起始画面" : ""
                                color: HyDesignerPageTheme.success
                                font.pixelSize: 11
                            }
                        }
                        TapHandler { onTapped: root.selectedId = itemRow.modelData.id }
                    }
                    ScrollBar.vertical: ScrollBar {}
                }
                Text {
                    anchors.centerIn: parent
                    visible: root.filteredPages.length === 0
                    text: !root.hasProject ? "请先打开工程"
                        : root.pages.length === 0 ? "暂无画面，点击新建画面"
                        : "没有匹配的画面"
                    color: HyDesignerPageTheme.textSecondary
                }
            }
            Rectangle {
                Layout.preferredWidth: 286
                Layout.fillHeight: true
                radius: HyDesignerPageTheme.radiusLg
                border.color: HyDesignerPageTheme.borderLight
                color: HyDesignerPageTheme.panelLight
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 10
                    Text {
                        text: "画面属性"
                        font.pixelSize: 14
                        font.bold: true
                        color: HyDesignerPageTheme.textPrimary
                    }
                    Text {
                        text: root.selectedPage() ? "页面 ID：" + root.selectedPage().id : "未选择画面"
                        Layout.fillWidth: true
                        wrapMode: Text.WrapAnywhere
                        color: HyDesignerPageTheme.textSecondary
                        font.pixelSize: 11
                    }
                    TextField {
                        id: renameField
                        Layout.fillWidth: true
                        enabled: root.hasProject && !!root.selectedPage()
                        text: root.pageTitle(root.selectedPage())
                    }
                    Button {
                        text: "保存画面名称"
                        Layout.fillWidth: true
                        enabled: root.hasProject && !!root.selectedPage()
                        onClicked: root.renamePage()
                    }
                    Button {
                        text: root.selectedPage() && root.selectedPage().id === root.entryPageId
                            ? "当前起始画面" : "设为起始画面"
                        Layout.fillWidth: true
                        enabled: root.hasProject && !!root.selectedPage()
                            && root.selectedPage().id !== root.entryPageId
                        onClicked: root.changeEntry()
                    }
                    Button {
                        text: "在画布中打开"
                        Layout.fillWidth: true
                        enabled: root.hasProject && !!root.selectedPage()
                        onClicked: {
                            if (root.hostShell) root.hostShell.navigateTo("screen.canvas", { screenId: root.selectedPage().id })
                        }
                    }
                    Button {
                        text: "复制画面"
                        Layout.fillWidth: true
                        enabled: root.hasProject && !!root.selectedPage()
                        onClicked: root.duplicatePage()
                    }
                    Button {
                        text: "删除画面"
                        Layout.fillWidth: true
                        enabled: root.hasProject && root.pages.length > 1
                        onClicked: deleteDialog.open()
                    }
                    Item { Layout.fillHeight: true }
                }
            }
        }
        Text {
            Layout.fillWidth: true
            text: root.feedback
            visible: root.feedback.length > 0
            color: HyDesignerPageTheme.textSecondary
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
    }
    Dialog {
        id: deleteDialog
        modal: true
        anchors.centerIn: parent
        title: "确认删除画面"
        standardButtons: Dialog.Yes | Dialog.No
        Text { text: "删除该画面及其全部对象？" }
        onAccepted: root.deletePage()
    }
}
