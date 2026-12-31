pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import Huayan.DesignSystem 1.0
import "../components" as DesignerComponents
import "canvascentered" as R4

// CLASSIFICATION: feature-only A0 candidate; not the default Designer shell.
// Reuses the real canvas renderer and Controller, with just one editing command.
ApplicationWindow {
    id: root
    objectName: "canvasCenteredA0"
    title: "Huayan Designer · A0"
    visible: true
    width: 1280
    height: 800
    minimumWidth: 800
    minimumHeight: 540
    color: HyTokens.surfacePanel

    readonly property var controller: projectDocumentController
    readonly property var currentProject: context.authority
    readonly property bool projectReady: context.hasAuthority && !!context.activePage
    property bool projectDirty: false
    property bool allowDiscardClose: false
    readonly property alias canvasContext: context

    function openProjectAt(filePath) {
        if (projectDirty) {
            context.status = "A0 有内存修改，请明确放弃后再打开其他工程"
            return false
        }
        context.invalidateGesture()
        const source = controller.canonicalProjectSourcePath(filePath)
        if (!source) { context.status = "无法定位真实工程文件"; return false }
        // Same existing safe open transaction and editing authority as the
        // established ProjectSession. A0 deliberately does not implement save.
        const tx = controller.beginOpenTransaction()
        const doc = controller.loadProject(source)
        const project = doc && doc.project
        const pages = project ? context.asList(project.pages) : []
        const validPages = pages.length > 0 && pages.every((page, i) =>
            page && typeof page.id === "string" && !!page.id
            && pages.findIndex(p => p && p.id === page.id) === i
            && (page.items === undefined || page.items === null
                || (typeof page.items === "object" && typeof page.items.length === "number")))
        if (!project || !project.projectId || !validPages
                || !controller.beginEditing(doc)) {
            controller.rollbackOpenTransaction(tx)
            context.status = "打开工程失败，保留上一有效会话"
            return false
        }
        controller.commitOpenTransaction(tx)
        if (!context.adoptSession(project.projectId, source, project.entryPageId || "")) {
            context.status = "工程画面身份无效"
            return false
        }
        context.status = "已打开 " + (project.name || project.projectId)
        return true
    }
    onClosing: function(close) {
        if (projectDirty && !allowDiscardClose) {
            close.accepted = false
            discardClose.open()
        }
    }

    R4.HyCanvasContext {
        id: context
        objectName: "canvasInteractionContext"
        controller: root.controller
        canvas: canvasPanel
        onGeometryCommitted: function(receipt) { root.projectDirty = true }
    }
    FileDialog {
        id: openDialog
        title: "打开 Huayan 工程"
        nameFilters: ["Huayan 工程 (*.hy)", "所有文件 (*)"]
        onAccepted: root.openProjectAt(root.controller.urlToLocalFile(String(selectedFile)))
    }
    Dialog {
        id: discardClose
        anchors.centerIn: parent
        title: "放弃 A0 内存位置修改？"
        modal: true
        standardButtons: Dialog.Discard | Dialog.Cancel
        onDiscarded: {
            root.allowDiscardClose = true
            root.close()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 4
        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 8
            Button {
                text: "打开工程"
                enabled: !root.projectDirty
                onClicked: openDialog.open()
            }
            ComboBox {
                objectName: "a0PageSelector"
                model: context.pages
                textRole: "title"
                valueRole: "id"
                Layout.preferredWidth: 220
                currentIndex: context.pages.findIndex(p => p.id === context.activePageId)
                enabled: root.projectReady
                onActivated: index => context.switchPage(context.pages[index].id)
            }
            Label {
                Layout.fillWidth: true
                elide: Text.ElideRight
                text: root.projectReady
                    ? (root.currentProject.name || root.currentProject.projectId)
                    : "尚未打开有效工程"
                color: HyTokens.textPrimary
            }
            Label {
                text: "A0 · 仅位置命令 · 内存验证，不写盘"
                color: HyTokens.textSecondary
            }
        }
        Item {
            id: canvasHost
            Layout.fillWidth: true
            Layout.fillHeight: true
            DesignerComponents.HyCanvasPanel {
                id: canvasPanel
                objectName: "a0CanvasPanel"
                anchors.fill: parent
                projectId: context.projectId
                projectName: root.currentProject.name || ""
                projectSourcePath: context.canonicalSourcePath
                hasProject: root.projectReady
                currentPageWidth: context.activePage ? context.activePage.width || 1920 : 1920
                currentPageHeight: context.activePage ? context.activePage.height || 1080 : 1080
                // Existing UI is a renderer only in A0. Its legacy write
                // paths, toolbar and keyboard shortcuts must not be usable.
                enabled: false
                toolboxOpen: false
            }
            // The user interacts with the actual rendered canvas coordinates.
            // This input layer owns no engineering state or fallback mutation.
            MouseArea {
                id: pointer
                objectName: "a0CanvasInput"
                anchors.fill: parent
                enabled: root.projectReady
                acceptedButtons: Qt.LeftButton
                property var gesture: null
                property point pressPoint: Qt.point(0, 0)
                property point previewPosition: Qt.point(0, 0)
                readonly property var renderLayer: canvasPanel.canvasItemsLayerItem
                function locate(mx, my) {
                    const point = mapToItem(renderLayer, mx, my)
                    const viewport = canvasPanel.canvasViewportItem
                    const vp = mapToItem(viewport, mx, my)
                    if (vp.x < canvasPanel.canvasRulerSize || vp.y < canvasPanel.canvasRulerSize
                            || vp.x > viewport.width || vp.y > viewport.height)
                        return { id: "", x: point.x, y: point.y }
                    const widgets = context.asList(canvasPanel.canvasWidgets)
                    for (let i = widgets.length - 1; i >= 0; --i) {
                        const w = widgets[i]
                        if (point.x >= w.x && point.y >= w.y
                                && point.x <= w.x + w.w && point.y <= w.y + w.h)
                            return { id: w.id, x: point.x, y: point.y }
                    }
                    return { id: "", x: point.x, y: point.y }
                }
                onPressed: function(mouse) {
                    gesture = null
                    const hit = locate(mouse.x, mouse.y)
                    if (!hit.id) { context.select([]); return }
                    if (mouse.modifiers & Qt.ShiftModifier) {
                        const ids = context.selectedWidgetIds.slice()
                        const i = ids.indexOf(hit.id)
                        if (i < 0) ids.push(hit.id)
                        else ids.splice(i, 1)
                        context.select(ids)
                        return
                    }
                    context.select([hit.id])
                    gesture = context.beginPosition()
                    if (gesture) {
                        pressPoint = Qt.point(hit.x, hit.y)
                        previewPosition = Qt.point(gesture.x, gesture.y)
                    }
                }
                onPositionChanged: function(mouse) {
                    if (!gesture || !context.tokenMatches(gesture)) return
                    const p = mapToItem(renderLayer, mouse.x, mouse.y)
                    previewPosition = Qt.point(gesture.x + p.x - pressPoint.x,
                                               gesture.y + p.y - pressPoint.y)
                }
                onReleased: {
                    if (gesture)
                        context.commitPosition(gesture, previewPosition.x, previewPosition.y)
                    gesture = null
                }
                onCanceled: { context.cancelPosition(); gesture = null }

                Rectangle {
                    visible: !!pointer.gesture && context.tokenMatches(pointer.gesture)
                        && (pointer.previewPosition.x !== pointer.gesture.x
                            || pointer.previewPosition.y !== pointer.gesture.y)
                    readonly property point p1: pointer.renderLayer
                        ? pointer.renderLayer.mapToItem(pointer, pointer.previewPosition.x, pointer.previewPosition.y)
                        : Qt.point(0, 0)
                    readonly property point p2: pointer.renderLayer && pointer.gesture
                        ? pointer.renderLayer.mapToItem(pointer, pointer.previewPosition.x + pointer.gesture.width,
                                                   pointer.previewPosition.y + pointer.gesture.height)
                        : p1
                    x: p1.x
                    y: p1.y
                    width: Math.max(0, p2.x - p1.x)
                    height: Math.max(0, p2.y - p1.y)
                    color: "transparent"
                    border.color: HyTokens.brandPrimary
                    border.width: 2
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 8
            Label {
                objectName: "a0SelectionStatus"
                text: context.selection.identityKind === "single"
                    ? "已选：" + context.selection.primaryWidgetId
                    : context.selection.identityKind === "multiple"
                        ? "已多选 " + context.selectedWidgetIds.length + " 个图元"
                        : "未选中单图元"
                color: HyTokens.textPrimary
            }
            Label {
                Layout.fillWidth: true
                text: context.status
                elide: Text.ElideRight
                color: HyTokens.textSecondary
            }
        }
    }
}
