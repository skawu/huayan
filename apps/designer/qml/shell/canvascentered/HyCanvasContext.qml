pragma ComponentBehavior: Bound

import QtQuick
import "HyIdentityReadout.js" as Identity

// UI interaction state only. All engineering values are fresh projections of
// the existing editing authority. B1a adds receipt-based position history.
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
    property int treeEpoch: 0
    property int projectionRevision: -1
    property int operationSequence: 0
    property var activeOperation: null
    property string status: ""
    signal geometryCommitted(var receipt)
    signal historyCommitted(var receipt, bool redo)
    signal externalAuthorityChanged()
    property var undoReceipts: []
    property var redoReceipts: []
    property int historyRevision: -1
    property bool ownCanvasTransaction: false
    property bool openingSession: false
    property bool recoveryBlocked: false
    onRecoveryBlockedChanged: if (recoveryBlocked) invalidateGesture()
    readonly property bool canUndo: historyAvailable(false)
    readonly property bool canRedo: historyAvailable(true)

    readonly property var authority: controller && controller.hasEditingSession
        ? (controller.editingDocument.project || {}) : ({})
    readonly property bool hasAuthority: authorityMatches()
    // Re-selecting a page after a revision-only rollback refreshes read-only UI.
    readonly property var pages: { projectionRevision; return freshPages() }
    readonly property var activePage: { projectionRevision; return uniquePage(activePageId) }
    readonly property var selection: resolveSelection(selectedWidgetIds)
    readonly property var selectedItem: {
        projectionRevision
        const current = selection
        return current.identityKind === "single" ? uniqueItem(uniquePage(activePageId), current.primaryWidgetId) : null
    }
    // Actual canonical identity only, re-evaluated on current authority and
    // revision. Selection remains the graphic identity; this view cannot write.
    readonly property var selectedIdentity: {
        projectionRevision
        const item = selectedItem
        if (!item || !authorityMatches() || !projectionMatches()) return null
        const objects = asList(controller.editingObjectInstances())
        const types = asList(controller.editingObjectTypes())
        const connections = asList(controller.editingMeasurementConnections())
        const allRefs = asList(controller.editingMemberPresentationRefs())
        const builtins = asList((controller.assetCatalog() || {}).components)
        const local = asList((controller.userComponentCatalog() || {}).components)
        const asset = Identity.assetIdentity(item,builtins,local)
        let schema = []
        // For a declared but unresolved version/ID never borrow a different
        // asset's property definitions. Unpinned legacy and explicitly
        // matched catalog items can use the actual component registry.
        if (asset.state === "matched" || asset.state === "unpinned" || asset.state === "unspecified") {
            if (asset.definition && asset.definition.propertySchema)
                schema = asList(asset.definition.propertySchema)
            else
                schema = asList((controller.componentSchemaFor(item.type) || {}).properties)
        }
        const explicit = Identity.explicitObject(item,objects,types)
        const member = Identity.memberIdentity(item,activePageId,objects,types,connections,allRefs,schema)
        const separateAsset = item.assetRef === undefined ? ""
            : (typeof item.assetRef === "string" ? item.assetRef : JSON.stringify(item.assetRef))
        return { asset: asset, explicit: explicit, member: member, legacyAssetRef: separateAsset }
    }
    // Page-qualified immutable row receipts: no stale revision/ABA or session callback.
    readonly property var resourceRows: {
        treeEpoch
        const rows = []
        for (const page of freshPages()) {
            const key = { projectId: projectId, generation: generation, source: canonicalSourcePath,
                          revision: controller.editingRevision, epoch: treeEpoch, pageId: page.id }
            const items = asList(page.items)
            const titles = items.map((item, index) => root.displayItemTitle(item, index))
            const types = items.map(item => root.displayItemType(item))
            const row = (item, index) => Object.freeze(Object.assign({}, key, {
                itemId: item ? item.id : "",
                title: item ? (titles.filter(title => title === titles[index]).length > 1
                    ? titles[index] + " · " + types[index] + (titles.filter((title, i) => title === titles[index] && types[i] === types[index]).length > 1 ? " " + (index+1) : "")
                    : titles[index]) : String(page.title || "未命名画面"),
                type: item ? (item.type || "") : "画面"
            }))
            rows.push(row(null))
            for (let index = 0; index < items.length; ++index) rows.push(row(items[index], index))
        }
        return rows
    }
    function displayItemType(item) {
        const translated = canvas.widgetTypeLabel(item)
        return translated === item.type || !translated ? "图元" : translated
    }
    function displayItemTitle(item, index) {
        const authorTitle = item.properties && (item.properties.title || item.properties.label) || item.title || item.label || item.displayLabel
        if (authorTitle) return String(authorTitle)
        const label = displayItemType(item)
        const page = uniquePage(activePageId)
        const ordinal = index === undefined && page
            ? asList(page.items).findIndex(value => value.id === item.id) : index
        return label + (ordinal >= 0 ? " " + (ordinal + 1) : "")
    }
    function activateResource(row) {
        if (!row || !authorityMatches() || row.projectId !== projectId
                || row.generation !== generation || row.source !== canonicalSourcePath
                || row.revision !== controller.editingRevision || row.epoch !== treeEpoch) {
            status = "工程树上下文已变化，请重新选择"
            return false
        }
        const page = uniquePage(row.pageId)
        if (!page || (row.itemId && !uniqueItem(page, row.itemId))) {
            status = "无法定位唯一图元或画面"
            return false
        }
        if ((activePageId !== row.pageId || !projectionMatches()) && !switchPage(row.pageId))
            return false
        if (!row.itemId) { select([]); return true }
        if (select([row.itemId]) !== "single") return false
        const item = uniqueItem(page, row.itemId)
        // At 100% or a panned viewport, bring an off-screen target into view.
        const v = canvas.canvasViewportItem
        const layer = canvas.canvasItemsLayerItem
        const center = layer.mapToItem(v, item.x + item.width/2, item.y + item.height/2)
        if (center.x < canvas.canvasRulerSize || center.y < canvas.canvasRulerSize
                || center.x > v.width || center.y > v.height) {
            canvas.fitMode = false
            canvas.canvasPanX += (v.width + canvas.canvasRulerSize)/2 - center.x
            canvas.canvasPanY += (v.height + canvas.canvasRulerSize)/2 - center.y
        }
        status = "已定位 " + (item.properties && item.properties.title || item.id)
        return true
    }

    function asList(value) {
        if (!value || typeof value !== "object" || typeof value.length !== "number")
            return []
        return Array.from(value)
    }
    function authorityMatches() {
        return !!canonicalSourcePath && !!projectId && !!controller && controller.hasEditingSession
            && (controller.editingDocument.project || {}).projectId === projectId
            && generation === controller.editingSessionGeneration
    }
    function writeAllowed() {
        return authorityMatches() && !recoveryBlocked && !controller.recoveryRequired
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
    function resetHistory() {
        undoReceipts = []
        redoReceipts = []
        historyRevision = controller && controller.hasEditingSession ? controller.editingRevision : -1
    }
    function historyAvailable(redo) {
        const stack = redo ? redoReceipts : undoReceipts
        const entry = stack.length ? stack[stack.length-1] : null
        return !!entry && writeAllowed() && projectionMatches() && !activeOperation && !ownCanvasTransaction
            && historyRevision === controller.editingRevision && entry.pageId === activePageId
            && entry.projectId === projectId && entry.sourcePath === canonicalSourcePath && entry.generation === generation
    }
    function recordPositionReceipt(receipt) {
        const entry = Object.freeze({receipt:receipt, pageId:receipt.pageId, projectId:projectId,
            sourcePath:canonicalSourcePath, generation:generation})
        const next = undoReceipts.concat([entry])
        undoReceipts = next.length > 50 ? next.slice(next.length-50) : next
        redoReceipts = []
        historyRevision = controller.editingRevision
    }
    function applyPositionHistory(redo) {
        if (!historyAvailable(redo)) {
            status = "无法撤销或重做：工程、画面或修订已变化"
            return false
        }
        invalidateGesture()
        const source = redo ? redoReceipts : undoReceipts
        const entry = source[source.length-1]
        const expectedRevision = historyRevision
        let ok = false
        ownCanvasTransaction = true
        try { ok = controller.applyEditingCanvasHistory(entry.receipt, redo, expectedRevision) }
        finally { ownCanvasTransaction = false }
        if (!ok) {
            status = "工程拒绝撤销或重做：" + (controller.lastError || "修订或内容冲突")
            return false
        }
        // Only an acknowledged canonical transaction moves the history cursor.
        if (redo) { redoReceipts = source.slice(0,-1); undoReceipts = undoReceipts.concat([entry]) }
        else { undoReceipts = source.slice(0,-1); redoReceipts = redoReceipts.concat([entry]) }
        historyRevision = controller.editingRevision
        status = (redo ? "已重做位置" : "已撤销位置") + " · 修订 " + historyRevision
        historyCommitted(entry.receipt, redo)
        return true
    }
    function noteExternalAuthorityChange() {
        if (ownCanvasTransaction || openingSession || !authorityMatches()) return
        // An intervening edit, even if a later rollback restores its revision,
        // invalidates the receipt chain. It can never revive by ABA.
        resetHistory()
        externalAuthorityChanged()
    }
    function adoptSession(id, sourcePath, entryId) {
        invalidateGesture()
        resetHistory()
        treeEpoch += 1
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
            : (list.length > 0 && uniquePage(list[0].id) ? switchPage(list[0].id) : list.length === 0)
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
        if (!writeAllowed() || current.identityKind !== "single" || !validGeometry(item) || item.groupId) {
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
            && frozen.commandId === "canvas.position" && writeAllowed()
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
        // Match existing Designer logical-pixel positioning. A zoomed
        // pointer maps to binary fractions, not an authored precision value.
        // Quantize only changed axes; a click or unchanged authored axis
        // must not rewrite historical fractional geometry.
        x = x === item.x ? item.x : Math.min(Math.floor(page.width - item.width), Math.round(x))
        y = y === item.y ? item.y : Math.min(Math.floor(page.height - item.height), Math.round(y))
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
        let receipt
        ownCanvasTransaction = true
        try { receipt = controller.commitEditingCanvasItems(frozen.pageId, patches, frozen.expectedRevision) }
        finally { ownCanvasTransaction = false }
        if (!receipt || receipt.pageId !== frozen.pageId || receipt.beforeDigest === receipt.afterDigest) {
            status = "工程拒绝位置命令：" + (controller.lastError || "修订或标识冲突")
            return false
        }
        recordPositionReceipt(receipt)
        status = "已提交图元位置 · 修订 " + controller.editingRevision
        geometryCommitted(receipt)
        return true
    }

    // Same page ID stays selected even if an external authority mutation has
    // changed page order. Any stale pointer operation is invalidated by revision.
    property Connections authorityChanges: Connections {
        target: root.controller
        function onEditingRevisionChanged() {
            root.treeEpoch += 1
            root.noteExternalAuthorityChange()
            // Some existing save-projection paths intentionally advance only
            // the revision. A rollback can then restore that revision alone.
            root.invalidateGesture()
            if (root.projectionRevision !== root.controller.editingRevision)
                root.projectionRevision = -1
        }
        function onEditingDocumentChanged() {
            root.treeEpoch += 1
            root.noteExternalAuthorityChange()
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
