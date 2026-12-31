pragma ComponentBehavior: Bound

import QtQuick

// UI interaction state only. All engineering values are fresh projections of
// the existing editing authority. A0 implements one command: position.
QtObject {
    id: root
    required property var controller
    required property var canvas

    property string projectId: ""
    property string canonicalSourcePath: ""
    property var generation: 0
    property string activePageId: ""
    property var selectedWidgetIds: []
    property int selectionEpoch: 0
    property int projectionRevision: -1
    property int operationSequence: 0
    property var activeOperation: null
    property string status: ""
    signal geometryCommitted(var receipt)

    readonly property var authority: controller && controller.hasEditingSession
        ? (controller.editingDocument.project || {}) : ({})
    readonly property bool hasAuthority: authorityMatches()
    // Re-selecting a page after a revision-only rollback refreshes read-only UI.
    readonly property var pages: { projectionRevision; return freshPages() }
    readonly property var activePage: { projectionRevision; return uniquePage(activePageId) }
    readonly property var selection: resolveSelection(selectedWidgetIds)

    function asList(value) {
        if (!value || typeof value !== "object" || typeof value.length !== "number")
            return []
        return Array.from(value)
    }
    function authorityMatches() {
        return !!canonicalSourcePath && !!projectId && !!controller && controller.hasEditingSession
            && (controller.editingDocument.project || {}).projectId === projectId
            && !controller.recoveryRequired && generation === controller.editingSessionGeneration
    }
    function freshPages() {
        return authorityMatches() ? asList((controller.editingDocument.project || {}).pages) : []
    }
    function uniquePage(id) {
        if (!id) return null
        const matches = freshPages().filter(p => p && p.id === id)
        return matches.length === 1 ? matches[0] : null
    }
    function uniqueItem(page, id) {
        if (!page || typeof id !== "string" || !id) return null
        const matches = asList(page.items).filter(item => item && item.id === id)
        return matches.length === 1 ? matches[0] : null
    }
    function projectionMatches() {
        const projected = (canvas._loadedPages || [])[canvas.currentPageIndex]
        return !!projected && projected.id === activePageId && canvas.projectId === projectId
            && canvas.projectSourcePath === canonicalSourcePath
            && projectionRevision === controller.editingRevision
    }
    function resolveSelection(ids) {
        const result = {
            sessionKey: { projectId: projectId, canonicalSourcePath: canonicalSourcePath,
                          generation: generation },
            activePageId: activePageId,
            selectedWidgetIds: ids.slice(),
            primaryWidgetId: "",
            identityKind: "none",
            editingRevision: controller && controller.hasEditingSession
                ? controller.editingRevision : -1,
            resolved: null
        }
        const page = uniquePage(activePageId)
        if (!authorityMatches() || !page || !projectionMatches()) {
            result.identityKind = ids.length ? "invalid" : "none"
            return result
        }
        if (!ids.length) return result
        const valid = ids.every((id, i) => ids.indexOf(id) === i && !!uniqueItem(page, id))
        if (!valid) {
            result.identityKind = "invalid"
            return result
        }
        if (ids.length > 1) {
            result.identityKind = "multiple"
            return result
        }
        const item = uniqueItem(page, ids[0])
        result.primaryWidgetId = item.id
        result.identityKind = "single"
        result.resolved = { widgetRef: item.id, objectRef: item.objectRef || null }
        return result
    }

    function invalidateGesture() {
        selectionEpoch += 1
        activeOperation = null
    }
    function select(ids) {
        invalidateGesture()
        selectedWidgetIds = asList(ids)
        const current = resolveSelection(selectedWidgetIds)
        canvas.setWidgetSelection(current.identityKind === "single" || current.identityKind === "multiple"
            ? selectedWidgetIds : [], current.identityKind === "multiple")
        if (current.identityKind === "invalid") status = "选择标识无效或存在歧义，请重新选择"
        return current.identityKind
    }
    function switchPage(id) {
        const page = uniquePage(id)
        if (!page) { status = "无法定位唯一的工程画面"; return false }
        activePageId = id
        const index = freshPages().findIndex(p => p.id === id)
        const projected = canvas.adoptEditingPages(index)
        projectionRevision = projected ? controller.editingRevision : -1
        select([])
        if (!projected) return false
        canvas.fitCanvas()
        return true
    }
    function adoptSession(id, sourcePath, entryId) {
        invalidateGesture()
        generation = controller.editingSessionGeneration
        projectId = id
        canonicalSourcePath = sourcePath
        activePageId = ""
        projectionRevision = -1
        selectedWidgetIds = []
        canvas.objectBindings = ({})  // only legacy display cache, never written by A0
        const entry = uniquePage(entryId)
        const list = freshPages()
        return entry ? switchPage(entryId)
            : (list.length > 0 && uniquePage(list[0].id) ? switchPage(list[0].id) : false)
    }

    function finiteCoordinate(v) {
        return typeof v === "number" && Number.isFinite(v) && Math.abs(v) <= Number.MAX_SAFE_INTEGER
    }
    function validGeometry(item) {
        return item && finiteCoordinate(item.x) && finiteCoordinate(item.y)
            && finiteCoordinate(item.width) && finiteCoordinate(item.height)
            && item.width > 0 && item.height > 0
    }
    function beginPosition() {
        activeOperation = null
        const current = resolveSelection(selectedWidgetIds)
        const item = uniqueItem(uniquePage(activePageId), current.primaryWidgetId)
        if (current.identityKind !== "single" || !validGeometry(item) || item.groupId) {
            status = "当前选择不能执行单图元位置命令"
            return null
        }
        const token = Object.freeze({
            sessionKey: Object.freeze(current.sessionKey), pageId: current.activePageId, widgetId: item.id,
            expectedRevision: current.editingRevision, selectionEpoch: selectionEpoch,
            commandId: "canvas.position", sequence: ++operationSequence,
            x: item.x, y: item.y, width: item.width, height: item.height
        })
        activeOperation = token
        return token
    }
    function tokenMatches(token) {
        const frozen = activeOperation
        const current = resolveSelection(selectedWidgetIds)
        // The caller's token is a receipt, never the source of an updated
        // revision. Compare against the private frozen gesture itself.
        return !!token && !!frozen && token.sequence === frozen.sequence
            && frozen.commandId === "canvas.position" && authorityMatches()
            && frozen.sessionKey.projectId === projectId
            && frozen.sessionKey.canonicalSourcePath === canonicalSourcePath
            && frozen.sessionKey.generation === generation
            && frozen.selectionEpoch === selectionEpoch
            && frozen.pageId === activePageId && current.identityKind === "single"
            && frozen.widgetId === current.primaryWidgetId
            && frozen.expectedRevision === controller.editingRevision
    }
    function cancelPosition() { activeOperation = null }
    function commitPosition(token, x, y) {
        if (!tokenMatches(token)) {
            if (token && activeOperation && token.sequence === activeOperation.sequence)
                activeOperation = null
            status = "工程、修订、画面或选择已变化，位置命令未写入"
            return false
        }
        // Consume the token even for a no-op or an invalid commit; the
        // authoritative expected revision comes from the frozen gesture.
        const frozen = activeOperation
        activeOperation = null
        const page = uniquePage(activePageId)
        const item = uniqueItem(page, frozen.widgetId)
        if (!validGeometry(item) || item.groupId
                || !finiteCoordinate(x) || !finiteCoordinate(y)
                || !finiteCoordinate(page.width) || !finiteCoordinate(page.height)
                || x < 0 || y < 0 || x + item.width > page.width || y + item.height > page.height) {
            status = "图元位置超出画面或几何无效，未写入"
            return false
        }
        if (x === item.x && y === item.y) {
            status = "位置未变化"
            return true
        }
        // Send stable-ID patches for the full existing page membership. The
        // Controller merges each patch with its canonical item, preserving
        // unknown fields, bindings, assets and presence of fields. No geometry
        // operation uses the display widgets' reconstructed serialization.
        const patches = asList(page.items).map(value => value.id === item.id
            ? { id: value.id, x: x, y: y } : { id: value.id })
        const receipt = controller.commitEditingCanvasItems(frozen.pageId, patches, frozen.expectedRevision)
        if (!receipt || receipt.pageId !== frozen.pageId || receipt.beforeDigest === receipt.afterDigest) {
            status = "工程拒绝位置命令：" + (controller.lastError || "修订或标识冲突")
            return false
        }
        status = "已提交图元位置 · 修订 " + controller.editingRevision
        geometryCommitted(receipt)
        return true
    }

    // Same page ID stays selected even if an external authority mutation has
    // changed page order. Any stale pointer operation is invalidated by revision.
    property Connections authorityChanges: Connections {
        target: root.controller
        function onEditingRevisionChanged() {
            // Some existing save-projection paths intentionally advance only
            // the revision. A rollback can then restore that revision alone.
            root.invalidateGesture()
            if (root.projectionRevision !== root.controller.editingRevision)
                root.projectionRevision = -1
        }
        function onEditingDocumentChanged() {
            // Rollback may restore an earlier revision without a document signal. A
            // gesture must never revive after *any* intervening document edit.
            // The successful A0 commit has already consumed its token.
            root.invalidateGesture()
            const page = root.uniquePage(root.activePageId)
            if (!root.authorityMatches() || !page) {
                root.projectionRevision = -1
                root.selectedWidgetIds = []
                root.canvas.setWidgetSelection([], false)
                return
            }
            const index = root.freshPages().findIndex(p => p.id === root.activePageId)
            // Reuse the existing CanvasPanel projection; no write on reloading.
            const projected = root.canvas.adoptEditingPages(index)
            root.projectionRevision = projected ? root.controller.editingRevision : -1
            const current = root.resolveSelection(root.selectedWidgetIds)
            root.canvas.setWidgetSelection(current.identityKind === "single" || current.identityKind === "multiple"
                ? root.selectedWidgetIds : [], current.identityKind === "multiple")
        }
    }
}
