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
    title: "Huayan Designer · R4 工作台"
    visible: true
    width: 1280
    height: 800
    minimumWidth: 800
    minimumHeight: 540
    color: HyTokens.surfacePanel

    readonly property var controller: projectDocumentController
    readonly property var currentProject: context.authority
    readonly property bool projectReady: context.hasAuthority
    readonly property bool canvasReady: projectReady && !!context.activePage
    readonly property var desktopAppearance: typeof designerAppearance !== "undefined" ? designerAppearance : null
    property bool treeVisible: true
    property bool inspectorVisible: true
    Component.onCompleted: if (desktopAppearance) HyTheme.attachAppearance(desktopAppearance)
    Component.onDestruction: if (desktopAppearance) HyTheme.detachAppearance(desktopAppearance)
    palette.window: HyTokens.surfacePanel
    palette.windowText: HyTokens.textPrimary
    palette.base: HyTokens.surfacePanel
    palette.text: HyTokens.textPrimary
    palette.button: HyTokens.surfacePanelAlt
    palette.buttonText: HyTokens.textPrimary
    palette.highlight: HyTokens.selectionBackground
    palette.highlightedText: HyTokens.selectionText
    property bool projectDirty: false
    property bool allowDiscardClose: false
    property string savedReceiptDigest: ""
    property string currentReceiptDigest: ""
    property string sourceFingerprint: ""
    property string savedProjectionFingerprint: ""
    property bool saveGuardUnknown: false
    readonly property bool recoveryBlocked: saveGuardUnknown || controller.recoveryRequired
    readonly property bool saveAvailable: projectDirty && context.hasAuthority && !recoveryBlocked && !context.activeOperation
    function updateDirtyFromReceipt(digest, initial) {
        if (!savedReceiptDigest && initial && !projectDirty) savedReceiptDigest = initial
        currentReceiptDigest = digest
        projectDirty = !savedReceiptDigest || currentReceiptDigest !== savedReceiptDigest
    }
    function projectionFingerprint() {
        // Comparison-only dirty indicator. It is never replayed or persisted.
        return Qt.md5(JSON.stringify(controller.editingDocument))
    }
    function diskFingerprint(path) {
        const text = controller.readTextFile(path)
        // Single-writer preflight only: detect an already changed file before
        // entering the canonical repository. This is NOT an atomic cross-process
        // compare-and-swap or a second writable document/serializer.
        return text ? Qt.md5(text) : ""
    }
    function saveProjectAt(path) {
        if (recoveryBlocked) { context.status = "保存结果待恢复，禁止重新提交；请先核对原工程"; return false }
        if (!context.hasAuthority || context.activeOperation || !path
                || path !== context.canonicalSourcePath || controller.canonicalProjectSourcePath(path) !== path) {
            context.status = "保存被拒绝：当前工程、路径或操作状态不一致"
            return false
        }
        if (!projectDirty) { context.status = "没有待保存修改"; return true }
        const current = diskFingerprint(path)
        if (!current || current !== sourceFingerprint) {
            context.status = "磁盘工程已变化或无法读取；未提交，请保留当前修改并核对原工程"
            return false
        }
        context.invalidateGesture()
        if (!controller.saveEditingProject(path)) {
            context.status = controller.recoveryRequired ? "保存结果未知 · 禁止重试，请核对原工程并恢复"
                : controller.canRetrySafely ? "保存未提交 · 可在解决问题后重试：" + controller.lastError
                : "保存被拒绝 · 未确认提交：" + controller.lastError
            return false
        }
        const saved = diskFingerprint(path)
        if (!saved) {
            saveGuardUnknown = true
            context.status = "保存后无法核对文件 · 禁止重试，请先恢复"
            return false
        }
        sourceFingerprint = saved
        savedReceiptDigest = currentReceiptDigest
        savedProjectionFingerprint = projectionFingerprint()
        projectDirty = false
        context.status = "已保存工程 · " + path
        return true
    }
    readonly property alias canvasContext: context

    function openProjectAt(filePath) {
        if (recoveryBlocked) { context.status = "当前工程保存结果待恢复，禁止切换工程"; return false }
        if (projectDirty) {
            context.status = "请先保存修改，或关闭并明确放弃后打开其他工程"
            return false
        }
        context.invalidateGesture()
        const source = controller.canonicalProjectSourcePath(filePath)
        if (!source) { context.status = "无法定位真实工程文件"; return false }
        // Same existing safe open transaction and editing authority as the
        // established ProjectSession. B1a writes only the current authority.
        const fingerprint = diskFingerprint(source)
        if (!fingerprint) { context.status = "无法读取工程文件"; return false }
        context.openingSession = true
        const tx = controller.beginOpenTransaction()
        const doc = controller.loadProject(source)
        const project = doc && doc.project
        const pages = project ? context.asList(project.pages) : []
        const validPages = project && project.pages && typeof project.pages === "object"
            && typeof project.pages.length === "number" && pages.every((page, i) =>
            page && typeof page.id === "string" && !!page.id
            && pages.findIndex(p => p && p.id === page.id) === i
            && (page.items === undefined || page.items === null
                || (typeof page.items === "object" && typeof page.items.length === "number"
                    && context.asList(page.items).every((it, j, items) => it && typeof it.id === "string" && !!it.id && items.findIndex(i => i && i.id === it.id) === j))))
        if (!project || !project.projectId || !validPages
                || !controller.beginEditing(doc)) {
            controller.rollbackOpenTransaction(tx)
            context.openingSession = false
            context.status = "打开工程失败，保留上一有效会话"
            return false
        }
        const previousId = context.projectId
        const previousPath = context.canonicalSourcePath
        const previousPage = context.activePageId
        if (!context.adoptSession(project.projectId, source, project.entryPageId || "")) {
            controller.rollbackOpenTransaction(tx)
            if (previousId) context.adoptSession(previousId, previousPath, previousPage)
            context.openingSession = false
            context.status = "工程画面身份无效，保留上一有效会话"
            return false
        }
        controller.commitOpenTransaction(tx)
        context.openingSession = false
        sourceFingerprint = fingerprint
        savedReceiptDigest = ""
        currentReceiptDigest = ""
        savedProjectionFingerprint = projectionFingerprint()
        projectDirty = false
        resourceTree.resetView()
        context.status = "已打开 " + (project.name || project.projectId)
        return true
    }
    onClosing: function(close) {
        if ((projectDirty || recoveryBlocked) && !allowDiscardClose) {
            close.accepted = false
            discardClose.open()
        }
    }

    R4.HyCanvasContext {
        id: context
        objectName: "canvasInteractionContext"
        controller: root.controller
        canvas: canvasPanel
        recoveryBlocked: root.recoveryBlocked
        onGeometryCommitted: function(receipt) { root.updateDirtyFromReceipt(receipt.afterDigest, receipt.beforeDigest) }
        onHistoryCommitted: function(receipt,redo) { root.updateDirtyFromReceipt(redo ? receipt.afterDigest : receipt.beforeDigest, "") }
        onExternalAuthorityChanged: {
            root.savedReceiptDigest = ""; root.currentReceiptDigest = ""
            root.projectDirty = root.projectionFingerprint() !== root.savedProjectionFingerprint
        }
    }
    FileDialog {
        id: openDialog
        title: "打开 Huayan 工程"
        nameFilters: ["Huayan 工程 (*.hy)", "所有文件 (*)"]
        onAccepted: root.openProjectAt(root.controller.urlToLocalFile(String(selectedFile)))
    }
    Dialog {
        id: discardClose
        objectName: "b1aDiscardClose"
        anchors.centerIn: parent
        title: root.recoveryBlocked ? "保存结果未知，确认关闭并保留磁盘恢复证据？" : "放弃未保存的位置修改？"
        modal: true
        standardButtons: Dialog.Discard | Dialog.Cancel
        onDiscarded: {
            root.allowDiscardClose = true
            root.close()
        }
    }

    Shortcut { sequences: [StandardKey.Save]; enabled: root.saveAvailable; onActivated: root.saveProjectAt(context.canonicalSourcePath) }
    Shortcut { sequences: [StandardKey.Undo]; enabled: context.canUndo; onActivated: context.applyPositionHistory(false) }
    Shortcut { sequences: [StandardKey.Redo]; enabled: context.canRedo; onActivated: context.applyPositionHistory(true) }
    ColumnLayout {
        anchors.fill: parent
        spacing: 1
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 56
            color: HyTokens.surfaceElevated
            RowLayout {
                anchors.fill: parent
                anchors.margins: HyTokens.spaceSm
                spacing: HyTokens.spaceSm
                Label { text: "HUAYAN"; font.bold: true; font.pixelSize: HyTokens.fontSizePanelTitle; color: HyTokens.brandPrimary }
                HyButton { objectName: "a1OpenProject"; text: "打开工程"; enabled: !root.projectDirty && !root.recoveryBlocked; onClicked: openDialog.open() }
                HyButton { objectName: "b1aSave"; text: "保存"; enabled: root.saveAvailable; onClicked: root.saveProjectAt(context.canonicalSourcePath)
                    ToolTip.visible: hovered; ToolTip.text: "单写者工程；保存前检查文件是否已变化，不支持多个进程同时保存" }
                HyButton { objectName: "b1aUndo"; text: "撤销"; enabled: context.canUndo; variant: "secondary"; onClicked: context.applyPositionHistory(false) }
                HyButton { objectName: "b1aRedo"; text: "重做"; enabled: context.canRedo; variant: "secondary"; onClicked: context.applyPositionHistory(true) }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1
                    Label { Layout.fillWidth: true; text: root.projectReady ? (root.currentProject.name || root.currentProject.projectId) : "未打开工程"; elide: Text.ElideRight; font.bold: true; font.pixelSize: HyTokens.fontSizePanelTitle; color: HyTokens.textPrimary }
                    Label { Layout.fillWidth: true; text: root.recoveryBlocked ? "保存待恢复 · 禁止重试" : root.projectDirty ? "位置已修改 · 尚未保存" : "设计工作台 · R4 开发候选 · 单写者"; elide: Text.ElideRight; font.pixelSize: HyTokens.fontSizeCaption; color: root.projectDirty ? HyTokens.stateWarning : HyTokens.textSecondary }
                }
                HyButton { objectName: "a1TreeToggle"; text: root.treeVisible ? "隐藏工程树" : "显示工程树"; variant: "secondary"; onClicked: root.treeVisible = !root.treeVisible }
                HyButton { objectName: "a1InspectorToggle"; text: root.inspectorVisible ? "隐藏检查器" : "显示检查器"; variant: "secondary"; onClicked: root.inspectorVisible = !root.inspectorVisible }
                ComboBox {
                    objectName: "a1Theme"
                    Layout.preferredWidth: 98
                    model: ["跟随系统", "浅色", "深色"]
                    currentIndex: ["System", "Light", "Dark"].indexOf(HyTheme.desired)
                    enabled: !!root.desktopAppearance
                    onActivated: index => HyTheme.choose(["System", "Light", "Dark"][index])
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 1
            R4.HyEngineeringResourceTree {
                id: resourceTree
                objectName: "a1EngineeringTree"
                Layout.fillHeight: true
                Layout.preferredWidth: root.width < 1050 ? 192 : 254
                visible: root.treeVisible
                context: root.canvasContext
            }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 300
                spacing: 1
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 40
                    color: HyTokens.surfacePanel
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: HyTokens.spaceSm
                        anchors.rightMargin: HyTokens.spaceSm
                        Label { Layout.fillWidth: true; text: context.activePage ? (context.activePage.title || context.activePage.id) : "画布"; color: HyTokens.textPrimary; elide: Text.ElideRight; font.bold: true }
                        HyButton { objectName: "a1Fit"; variant: canvasPanel.fitMode ? "primary" : "secondary"; text: "适应"; enabled: root.canvasReady; onClicked: canvasPanel.fitCanvas() }
                        HyButton { objectName: "a1100"; variant: !canvasPanel.fitMode && canvasPanel.canvasZoom === 100 ? "primary" : "secondary"; text: "100%"; enabled: root.canvasReady; onClicked: canvasPanel.resetCanvas() }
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
                visible: root.canvasReady
                projectId: context.projectId
                projectName: root.currentProject.name || ""
                projectSourcePath: context.canonicalSourcePath
                hasProject: root.canvasReady
                embeddedWorkbenchRenderer: true
                currentPageWidth: context.activePage ? context.activePage.width || 1920 : 1920
                currentPageHeight: context.activePage ? context.activePage.height || 1080 : 1080
                // Existing UI is a renderer only in A0. Its legacy write
                // paths, toolbar and keyboard shortcuts must not be usable.
                enabled: false
                toolboxOpen: false
            }
            Rectangle {
                objectName: "a1EmptyCanvas"
                anchors.fill: parent
                visible: !root.canvasReady
                color: HyTokens.surfaceCanvas
                Label {
                    objectName: "a1EmptyCanvasLabel"
                    anchors.centerIn: parent
                    width: parent.width - 2 * HyTokens.spaceLg
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    font.pixelSize: HyTokens.fontSizePanelTitle
                    color: HyTokens.textSecondary
                    text: root.projectReady ? "当前工程暂无画面" : "打开工程开始设计"
                }
            }
            // The user interacts with the actual rendered canvas coordinates.
            // This input layer owns no engineering state or fallback mutation.
            MouseArea {
                id: pointer
                objectName: "a0CanvasInput"
                anchors.fill: parent
                enabled: root.canvasReady
                acceptedButtons: Qt.LeftButton
                cursorShape: gesture ? Qt.ClosedHandCursor : Qt.ArrowCursor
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
            }
            R4.HyElementInspector {
                objectName: "a1Inspector"
                Layout.fillHeight: true
                Layout.preferredWidth: root.width < 1050 ? 206 : 288
                visible: root.inspectorVisible
                context: root.canvasContext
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
                text: context.status || "位置命令先编辑，保存后写入工程"
                elide: Text.ElideRight
                color: HyTokens.textSecondary
            }
        }
    }
}
